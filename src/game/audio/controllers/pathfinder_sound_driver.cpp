#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/banks/sound_asset_directories.h"
#include "game/audio/controllers/pathfinder_sound_detail.h"
#include "game/audio/memory/sound_heap.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/video/original_data/objects.h"
#include "game/string/string.h"

namespace nfs::audio {
using namespace pathfinderdetail;
namespace {
struct __attribute__((may_alias)) PathfinderAllocator {
    unsigned volatile dispatch;
    unsigned volatile referenceCount;
};
static_assert(sizeof(PathfinderAllocator) == 8);
static_assert(offsetof(PathfinderAllocator, referenceCount) == 4);

PathfinderAllocator& SharedAllocator() {
    return *reinterpret_cast<PathfinderAllocator*>(NFS_AT(bss_00912398));
}

PathfinderAllocator* NFS_THISCALL ConstructAllocator(PathfinderAllocator* self) {
    self->dispatch = NFS_AT(rdata_00896DFC, 0x34);
    self->referenceCount = 1;
    return self;
}

__attribute__((naked, noipa))
void NFS_THISCALL RestoreAllocatorBase(PathfinderAllocator*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_00894238)) : "memory");
}

void* NFS_THISCALL AllocateFromSoundHeap(PathfinderAllocator*, int size, const char*) {
    return AllocateSoundHeap(size, 0x1040u);
}

void NFS_THISCALL FreeSoundHeapBlock(PathfinderAllocator*, void* block, unsigned) {
    if (block != nullptr) memory::GeneralHeap::Free(block);
}

unsigned NFS_THISCALL AddAllocatorReference(PathfinderAllocator* self) {
    const unsigned count = self->referenceCount + 1u;
    self->referenceCount = count;
    return count;
}

unsigned NFS_THISCALL ReleaseAllocatorReference(PathfinderAllocator* self) {
    const unsigned count = self->referenceCount - 1u;
    self->referenceCount = count;
    if (count != 0u && (count & 0x80000000u) == 0u) return count;

    using DeleteSlot = PathfinderAllocator* NFS_THISCALL(PathfinderAllocator*, unsigned);
    auto* const destroy = *reinterpret_cast<DeleteSlot* const volatile*>(self->dispatch + 0x10u);
    destroy(self, 1u);
    return 0u;
}

__attribute__((naked, noipa))
PathfinderAllocator* NFS_THISCALL DeleteAllocator(PathfinderAllocator*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&RestoreAllocatorBase, &memory::runtime::ReleaseUnspecified);
}

void DestroySharedAllocator() {
    RestoreAllocatorBase(&SharedAllocator());
}

int InitializeSharedAllocator() {
    ConstructAllocator(&SharedAllocator());
    return runtime::ExitRegistry::RegisterAtExit(&DestroySharedAllocator);
}

// The two Open arguments stay pending through both install callbacks, then
// the three handler words join them. Native 4b658c removes all five together.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ConfigureDriver(unsigned device, const unsigned* options,
                     unsigned first, unsigned second, unsigned third) {
    asm volatile(
        "mov %[first],%%esi\n\tmov %[second],%%edi\n\tmov %[third],%%ebx\n\t"
        "push %[options]\n\tpush %[device]\n\tcall %P[open]\n\t"
        "call %P[install]\n\tcall %P[initialize]\n\t"
        "push %%ebx\n\tpush %%edi\n\tpush %%esi\n\tcall %P[hooks]\n\t"
        "add $20,%%esp\n\t"
        : : [device] "m"(device), [options] "m"(options),
            [first] "m"(first), [second] "m"(second), [third] "m"(third),
            [open] "i"(&AudioGroupRegistry::InstallMemoryCallbacks), [install] "i"(&Install_82bce0),
            [initialize] "i"(&RegistryClockDevice::Install), [hooks] "i"(&AudioGroupRegistry::InstallCallbacks)
        : "eax", "ecx", "edx", "ebx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
void PathfinderSoundController::Configure() {
    unsigned options[3] = {0, 0, 0};
    ConfigureDriver(reinterpret_cast<unsigned>(&SharedAllocator()), options, reinterpret_cast<unsigned>(&PathfinderSoundController::AnnouncePartUpdate),
                    CodeAddress(0x004b6430u), reinterpret_cast<unsigned>(&PathfinderSoundController::PursuitEventEntry));
}
namespace pathfinderdetail {
// Concat's physical three words remain below the stream-track packet across
// the second callback. The voice table is deliberately read again after Concat.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int BuildTrack(unsigned index, char* name) {
    PathfinderVoice* volatile* voices = &VoiceSlot(0);
    const char* prefix = SoundAssetDirectories::PathfinderPrefix();
    int result;
    asm volatile(
        "mov %[index],%%esi\n\tmov %[voices],%%ebx\n\tmov %[name],%%edi\n\t"
        "mov (%%ebx,%%esi,4),%%eax\n\tmov 0x14(%%eax),%%eax\n\t"
        "mov %[prefix],%%ecx\n\tpush %%eax\n\tpush %%ecx\n\tpush %%edi\n\tcall %P[concat]\n\t"
        "mov (%%ebx,%%esi,4),%%edx\n\tmov 0x24(%%edx),%%edx\n\t"
        "push $0x9c4\n\tpush %%edi\n\tpush %%edx\n\tcall %P[create]\n\t"
        "add $24,%%esp\n\t"
        : "=a"(result)
        : [index] "m"(index), [voices] "m"(voices), [name] "m"(name),
          [prefix] "m"(prefix), [concat] "i"(&::nfs::str::Concat),
          [create] "i"(&SoundTrackCommands::Create)
        : "ecx", "edx", "ebx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
// Send reuses the actual original input word for the context value. That same
// cell is the argument passed by address to track90, not a replacement local.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SendIncoming(volatile unsigned* argument) {
    PathfinderVoice* volatile* voices = &VoiceSlot(0);
    const unsigned context = NFS_AT(bss_009120E4);
    asm volatile(
        "mov %[argument],%%edi\n\tmov (%%edi),%%esi\n\t"
        "mov %[voices],%%edx\n\tmov (%%esi),%%eax\n\t"
        "mov (%%edx,%%eax,4),%%ecx\n\tpush 0x24(%%ecx)\n\tcall %P[track]\n\t"
        "mov %c[context],%%ecx\n\t"
        "mov 0x18(%%ecx),%%edx\n\tmov 0x10(%%edx),%%ecx\n\t"
        "mov %%ecx,(%%edi)\n\tmov (%%eax),%%edx\n\tadd $4,%%esp\n\t"
        "push %%edi\n\tmov %%eax,%%ecx\n\tcall *0x90(%%edx)\n\t"
        "movb $0,4(%%esi)\n\t"
        : : [argument] "m"(argument), [voices] "m"(voices), [context] "i"(context),
            [track] "i"(&PATH_gettrackimp)
        : "eax", "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ClearEventsAfterActive(PathfinderVoice* voice) {
    asm volatile("mov %[voice],%%esi\n\tpush $0x0f000000\n\t"
                 "movb $1,4(%%esi)\n\tcall %P[clear]\n\tadd $4,%%esp\n\t"
        : : [voice] "m"(voice), [clear] "i"(&SoundTrackCommands::ClearEvents)
        : "eax", "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace pathfinderdetail
}  // namespace nfs::audio

NFS_BIND_CODE(0x004b6130, nfs::audio::ConstructAllocator);
NFS_DIAGNOSTIC_CODE(0x004b6130, nfs::audio::ConstructAllocator);
NFS_BIND_CODE(0x004b6140, nfs::audio::RestoreAllocatorBase);
NFS_DIAGNOSTIC_CODE(0x004b6140, nfs::audio::RestoreAllocatorBase);
NFS_BIND_CODE(0x004b6150, nfs::audio::AllocateFromSoundHeap);
NFS_DIAGNOSTIC_CODE(0x004b6150, nfs::audio::AllocateFromSoundHeap);
NFS_BIND_CODE(0x004b61b0, nfs::audio::FreeSoundHeapBlock);
NFS_DIAGNOSTIC_CODE(0x004b61b0, nfs::audio::FreeSoundHeapBlock);
NFS_BIND_CODE(0x004b61d0, nfs::audio::AddAllocatorReference);
NFS_DIAGNOSTIC_CODE(0x004b61d0, nfs::audio::AddAllocatorReference);
NFS_BIND_CODE(0x004b61e0, nfs::audio::ReleaseAllocatorReference);
NFS_DIAGNOSTIC_CODE(0x004b61e0, nfs::audio::ReleaseAllocatorReference);
NFS_BIND_CODE(0x004b6200, nfs::audio::DeleteAllocator);
NFS_DIAGNOSTIC_CODE(0x004b6200, nfs::audio::DeleteAllocator);
NFS_BIND_CODE(0x008858d0, nfs::audio::InitializeSharedAllocator);
NFS_DIAGNOSTIC_CODE(0x008858d0, nfs::audio::InitializeSharedAllocator);
