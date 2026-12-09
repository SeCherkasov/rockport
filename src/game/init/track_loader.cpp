#include "game/world/roads/current_track.h"
#include "game/runtime/flow/manager.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/race/session/session_race_settings.h"
#include "game/init/track_loader.h"
#include "game/init/loader_storage.h"
#include "core/hook.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"
#include "game/world/original_data/objects.h"

namespace nfs::protect {
struct W_666240;
struct W_666320;
struct W_666470;
struct W_6664e0;
template <class T> unsigned ApplyHooked(unsigned first, unsigned second);
}  // namespace nfs::protect

namespace nfs::shape4 {
template <auto Slot, auto Name, unsigned Second, unsigned First>
void CreateGlobal();
}  // namespace nfs::shape4

namespace nfs::world {
void* FindByCode_722840(int code);
void TrackLoader_FinishedLoading();
}  // namespace nfs::world

namespace nfs::init {
namespace {

constexpr unsigned kAdvanceKey = 0x6e1da6ac;
constexpr unsigned kSecondKey = 0xbf068911;
constexpr unsigned kFinalKey = 0x3e058902;
constexpr unsigned kReady = 0x6c0f87bf;
constexpr unsigned kWaitingForTrack = 5;

// The result is stored before the pending pair is retired, and scopeActive
// is sampled as a BYTE before ADD8, exactly as 666D11..666D19.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned AdvanceAndReadScope(TrackLoader* self, LoadProgress* progress) {
    volatile unsigned frameAnchor = 0;
    (void)frameAnchor;
    unsigned active;
    asm volatile(
        "movl 4(%%esi), %%eax\n\t"
        "pushl %[key]\n\t"
        "pushl %%eax\n\t"
        "call %P[advance]\n\t"
        "movl %%eax, 4(%%esi)\n\t"
        "movzbl 0x14(%%edi), %%eax\n\t"
        "addl $8, %%esp"
        : "=a"(active)
        : "S"(self), "D"(progress), [key] "i"(kAdvanceKey),
          [advance] "i"(&protect::ApplyHooked<protect::W_666470>)
        : "ecx", "edx", "cc", "memory");
    return active;
}

// Keep the callback read inside the native pending pair; publication of the
// scope remains explicit typed C++ in LoadProgress::PublishScope.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned OpenScope(TrackLoader* self, LoadProgress* progress,
                   unsigned& previousCallback) {
    volatile unsigned frameAnchor = 0;
    (void)frameAnchor;
    unsigned value;
    unsigned previous;
    asm volatile(
        "movl 4(%%esi), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[open]\n\t"
        "movl (%%edi), %%edx\n\t"
        "addl $8, %%esp"
        : "=a"(value), "=d"(previous)
        : "S"(self), "D"(progress),
          [open] "i"(&protect::ApplyHooked<protect::W_6664e0>)
        : "ecx", "cc", "memory");
    previousCallback = previous;
    return value;
}

// Each call rereads operation before constructing its outgoing key pair.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned PollKey(TrackLoader* self, unsigned key) {
    volatile unsigned frameAnchor = 0;
    (void)frameAnchor;
    unsigned status;
    asm volatile(
        "movl 4(%%esi), %%eax\n\t"
        "pushl %%edi\n\t"
        "pushl %%eax\n\t"
        "call %P[poll]\n\t"
        "addl $8, %%esp"
        : "=a"(status)
        : "S"(self), "D"(key),
          [poll] "i"(&protect::ApplyHooked<protect::W_666240>)
        : "ecx", "edx", "cc", "memory");
    return status;
}

}  // namespace

LoadProgress& LoadProgress::Current() {
    return *reinterpret_cast<LoadProgress*>(NFS_AT(publishedGameFlow));
}

void LoadProgress::ClearScope() {
    if (scopeActive != 0) {
        scopeActive = 0;
    }
}

void LoadProgress::PublishScope(unsigned value, unsigned previousCallback) {
    if (previousCallback != 0) {
        callback = 0;
    }
    scopeActive = 1;
    scopeName = reinterpret_cast<const char*>(NFS_AT(rdata_008A91F4));
    scopeValue = value;
}

unsigned TrackLoader::PollStages(TrackLoader* self) {
    auto& progress = LoadProgress::Current();
    for (;;) {
        if (AdvanceAndReadScope(self, &progress) != 0) {
            progress.scopeActive = 0;
        }
        unsigned previousCallback;
        const unsigned scopeValue = OpenScope(self, &progress, previousCallback);
        progress.PublishScope(scopeValue, previousCallback);

        if (PollKey(self, kAdvanceKey) != kReady) {
            progress.waitReason = kWaitingForTrack;
            continue;
        }
        if (PollKey(self, kSecondKey) != kReady) {
            continue;
        }
        if (PollKey(self, kFinalKey) == kReady) {
            return kReady;
        }
        break;
    }

    shape4::CreateGlobal<
        NFS_COPY_LOCATION(worldModelPool), NFS_COPY_LOCATION(rdata_008B4A78),
        0x80u, 0x90u>();
    progress.ClearScope();
    return 0;
}

// Preserve the operation's two words through Find's additional word, with
// publication of the operation before the fresh track-code read.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void TrackLoader::Begin(TrackLoader* self) {
    volatile unsigned frameAnchor = 0;
    (void)frameAnchor;
    auto* progress = &LoadProgress::Current();
    auto* code = &static_cast<volatile ::nfs::race::SessionRaceSettings&>(::nfs::race::SessionRaceSettings::Current()).trackCode;
    asm volatile(
        "pushl $0\n\t"
        "pushl $0\n\t"
        "movl $5, 0x20(%%edi)\n\t"
        "call %P[operation]\n\t"
        "movl %%eax, 4(%%esi)\n\t"
        "movl (%%ebx), %%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[find]\n\t"
        "addl $12, %%esp\n\t"
        "movl %%eax, %c[track]"
        :
        : "S"(self), "D"(progress), "b"(code),
          [track] "i"(NFS_AT(currentTrackRecord)),
          [operation] "i"(&protect::ApplyHooked<protect::W_666320>),
          [find] "i"(&world::FindByCode_722840)
        : "eax", "ecx", "edx", "cc", "memory");
}

__attribute__((naked, noipa))
void NFS_THISCALL TrackLoader::Poll(TrackLoader*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[stages]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "testl %%eax, %%eax\n\t"
        "jnz 1f\n\t"
        "jmp %P[finish]\n\t"
        "1: ret"
        : : [stages] "i"(&TrackLoader::PollStages),
            [finish] "i"(&world::TrackLoader_FinishedLoading));
}

__attribute__((naked, noipa))
void NFS_THISCALL TrackLoader::Start(TrackLoader*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[begin]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "jmp %P[poll]"
        : : [begin] "i"(&TrackLoader::Begin), [poll] "i"(&TrackLoader::Poll));
}

__attribute__((naked, noipa))
void TrackLoader::GlobalCallback() {
    asm volatile(
        "pushl %[loader]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[begin]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl %[loader], %%ecx\n\t"
        "jmp %P[poll]"
        : : [loader] "i"(kTrackLoaderOperand),
            [begin] "i"(&TrackLoader::Begin), [poll] "i"(&TrackLoader::Poll));
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00666D00, nfs::init::TrackLoader::Poll);
NFS_DIAGNOSTIC_CODE(0x00666D00, nfs::init::TrackLoader::Poll);
NFS_BIND_CODE(0x00666F50, nfs::init::TrackLoader::Start);
NFS_DIAGNOSTIC_CODE(0x00666F50, nfs::init::TrackLoader::Start);
NFS_BIND_CODE(0x00666FA0, nfs::init::TrackLoader::GlobalCallback);
NFS_DIAGNOSTIC_CODE(0x00666FA0, nfs::init::TrackLoader::GlobalCallback);
