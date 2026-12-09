#include "game/runtime/flow/launch_flags.h"
#include "game/attrib/original_data/owned_record_names.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/attrib/database/current_database.h"
#include "game/frontend/widescreen.h"
#include "game/world/roads/trackstreamer.h"
#include "game/init/global_resource_load.h"
#include "platform/debug_break.h"
#include "game/input/replay/joylog_buffer.h"
#include "game/input/replay/replay_runtime_slots.h"
#include "game/frontend/language/language_services.h"
#include "game/string/shared_string_pool.h"
#include "game/world/streaming/track_streamer_memory.h"
#include "game/file/archives/resource_file.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/file/async/queued_file_service.h"
#include "game/file/async/memory_file.h"
#include "game/file/cache/resident_catalog.h"
#include "game/file/bfile_system.h"
#include "game/memory/heap/general_heap.h"
#include "game/render/scene/frame_renderer.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/dead/objects.h"
#include "game/file/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void NFS_THISCALL DatabaseFlush(void* self);
}
namespace nfs::audio {
void InitializeSoundLoad_4d1cc0();
}
namespace nfs::frontend {
void LoadCurrentLanguage();
}
namespace nfs::input {
unsigned GetData_660100(unsigned expected, unsigned unused);
}
namespace nfs::render {
unsigned NFS_THISCALL ResetSixSubobjects(void* self);
}

namespace nfs::init {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

using LoadVault = unsigned(void* data, unsigned name, unsigned context, unsigned flags);
using QueueTexture = void(unsigned, unsigned, unsigned, unsigned);

// Both providers declare void. These boundaries transport only their physical
// EAX replies, retaining native seeds without inventing Named return contracts.
__attribute__((naked, noipa)) unsigned FlushAllocatorContext(
    [[maybe_unused]] void* database, [[maybe_unused]] unsigned seed) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset ebp,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register ebp\n\t"
        "mov ecx,DWORD PTR [ebp+8]\n\t"
        "mov eax,DWORD PTR [ebp+12]\n\t"
        "call " NFS_ASM_CODE(4571184) "\n\t"
        "pop ebp\n\t"
        ".cfi_def_cfa esp,4\n\t"
        ".cfi_restore ebp\n\t"
        "ret\n\t"
        ".att_syntax prefix");
}

__attribute__((naked, noipa)) unsigned ReleaseFrontendImage(
    [[maybe_unused]] void* image, [[maybe_unused]] unsigned seed) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset ebp,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register ebp\n\t"
        "mov eax,DWORD PTR [ebp+12]\n\t"
        "push DWORD PTR [ebp+8]\n\t"
        "call " NFS_ASM_CODE(4609520) "\n\t"
        "add esp,4\n\t"
        "pop ebp\n\t"
        ".cfi_def_cfa esp,4\n\t"
        ".cfi_restore ebp\n\t"
        "ret\n\t"
        ".att_syntax prefix");
}
}  // namespace

unsigned GlobalResourceLoad::LoadGlobalChunks() {
    // Native664780 owns this one uninitialized pair for the whole sequence.
    // It is reused for file sizes, a texture key and the allocator context;
    // the second word must remain directly adjacent to the first.
    unsigned scratch[2];
    LoadMemoryFile();
    frontend::language::LanguageResources::Initialize();
    LoadMainAttributes(scratch[0]);
    QueueGlobalBundles();
    WaitForIdle();
    QueueLanguageAndScreen(scratch[0]);
    WaitForIdle();
    RenderStartupAndQueueTextures();
    WaitForIdle();
    InitializeStreamingAndSound();
    ReleaseMemoryFile();
    CheckMediaAvailability();
    const unsigned loaded = Global<unsigned>(NFS_AT(bss_009258A8));
    if (loaded != 0u) {
        return loaded;
    }
    return LoadFrontendAttributes(scratch);
}

void GlobalResourceLoad::LoadMemoryFile() {
    const unsigned name = NFS_AT(rdata_008A90B0);
    const unsigned bytes = static_cast<unsigned>(file::GetSize(Text(name)));
    void* const image = memory::GeneralHeap::Allocate(bytes, 0x1040u);
    file::QueuedFileService::Queue(image, Text(name), 0u, bytes,
        reinterpret_cast<unsigned>(&file::MemoryFile::Complete), image, nullptr);
    NFS_OBJ(bss_009258B4, .field_00) = image;
    file::QueuedFileService::BlockUntilLoaded(reinterpret_cast<unsigned>(image));
}

void GlobalResourceLoad::LoadMainAttributes(unsigned& sizeScratch) {
    // ReadWhole publishes to the caller's actual size word.
    void* const attributes = file::ReadWhole(
        Text(NFS_AT(rdata_008A9098)), reinterpret_cast<int*>(&sizeScratch), 0x1040u);
    Global<unsigned>(NFS_AT(bss_009258A4)) = CodeAt<LoadVault>(0x00664430u)(
        attributes, NFS_AT(rdata_008A9080, 0x14), 0u, 0u);
    memory::GeneralHeap::Free(attributes);
}

void GlobalResourceLoad::QueueGlobalBundles() {
    auto* bundle = file::ResourceFile::Create(Text(NFS_AT(rdata_008A9080)),
                                             1u, 9u, 0u, 0u);
    bundle->BeginLoad(nullptr, 0u);
    // Keep the original release/allocate order and use the same pool as the
    // accepted resource-file name field, without another owner for the image.
    str::SharedStringPool::Current().Release(bundle->name);
    bundle->name = str::SharedStringPool::Current().Allocate(Text(NFS_AT(rdata_008A906C)));
    bundle = file::ResourceFile::Create(Text(Global<unsigned>(NFS_AT(data_008F7EC4))),
                                       6u, 0u, 0u, 0u);
    bundle->BeginLoad(nullptr, 0u);
    bundle = file::ResourceFile::Create(Text(Global<unsigned>(NFS_AT(data_008F7EC8))),
                                       6u, 0u, 0u, 0u);
    bundle->BeginLoad(nullptr, 0u);
}

void GlobalResourceLoad::QueueLanguageAndScreen(unsigned& requestScratch) {
    CodeAt<QueueTexture>(0x00507dc0u)(Global<unsigned>(NFS_AT(data_008F7ED4)), 0u, 0u, 0u);
    // Native rereads the pack after the request, before waiting for it.
    file::StreamedTextureBindings::WaitForPack(
        reinterpret_cast<const void*>(Global<unsigned>(NFS_AT(data_008F7ED4))));
    frontend::LoadCurrentLanguage();
    const unsigned char wide = frontend::widescreen::UseRetailWidescreenAssets();
    auto* const bundle = file::ResourceFile::Create(
        Text(wide != 0u ? NFS_AT(rdata_008A904C) : NFS_AT(rdata_008A902C)), 1u, 0u, 0u, 0u);
    bundle->BeginLoad(nullptr, 0u);
    if (CodeAt<unsigned(unsigned, unsigned, unsigned)>(0x00503400u)(0xab0e817du, 0u, 0u) == 0u) {
        requestScratch = 0xab0e817du;
        CodeAt<void(unsigned*, unsigned, unsigned, unsigned, unsigned)>(0x00508b10u)(
            &requestScratch, 1u, 0u, 0u, 0u);
    }
}

void GlobalResourceLoad::RenderStartupAndQueueTextures() {
    void* const state = CodeAt<void*()>(0x006dfaf0u)();
    render::ResetSixSubobjects(state);
    At<unsigned>(state, 0x00) = 2u;
    render::FrameRenderer::RenderFrame();
    CodeAt<QueueTexture>(0x00507dc0u)(Global<unsigned>(NFS_AT(data_008F7ECC)), 0u, 0u, 0u);
    CodeAt<QueueTexture>(0x00507dc0u)(Global<unsigned>(NFS_AT(data_008F7ED0)), 0u, 0u, 0u);
    CodeAt<QueueTexture>(0x00507700u)(Global<unsigned>(NFS_AT(data_008F7EAC)), 0u, 0u, 0u);
    CodeAt<QueueTexture>(0x00507700u)(Global<unsigned>(NFS_AT(data_008F7EB0)), 0u, 0u, 0u);
    CodeAt<QueueTexture>(0x00507700u)(Global<unsigned>(NFS_AT(data_008F7EB4)), 0u, 0u, 0u);
    CodeAt<QueueTexture>(0x00507700u)(Global<unsigned>(NFS_AT(data_008F7EB8)), 0u, 0u, 0u);
    CodeAt<QueueTexture>(0x00507700u)(Global<unsigned>(NFS_AT(data_008F7EBC)), 0u, 0u, 0u);
    CodeAt<QueueTexture>(0x00507700u)(Global<unsigned>(NFS_AT(data_008F7EC0)), 0u, 0u, 0u);
    file::StreamedTextureBindings::WaitForPack(nullptr);
    file::StreamPackRegistry::WaitForSolidName(nullptr);
}

void GlobalResourceLoad::InitializeStreamingAndSound() {
    unsigned reserve = NFS_OBJ(data_008F7EF0) << 10;
    unsigned total = 0x07ef4000u;
    if (NFS_OBJ(reducedStreamingBudget) != 0u) {
        reserve -= 0x00040000u;
        total = 0x07eb4000u;
    }
    world::InitializeTrackStreamerMemory(
        &::nfs::world::TrackStreamer::Current(), total + reserve);
    NFS_OBJ(bss_00915FAC) = 7u;
    CodeAt<void NFS_THISCALL(void*, unsigned)>(0x0075c550u)(
        reinterpret_cast<void*>(NFS_AT(carLoaderStorage)), reserve);
    audio::InitializeSoundLoad_4d1cc0();
    file::QueuedFileService::BlockWhileBusy();
}

void GlobalResourceLoad::ReleaseMemoryFile() {
    void* const node = NFS_OBJ(bss_009258B4, .field_00);
    if (node != nullptr) {
        void* const back = At<void*>(node, 0x00);
        void* const forward = At<void*>(node, 0x04);
        At<void*>(forward, 0x00) = back;
        At<void*>(back, 0x04) = forward;
        file::ResidentFileCatalog::Refresh();
        memory::GeneralHeap::Free(node);
    }
    NFS_OBJ(bss_009258B4, .field_00) = nullptr;
}

void GlobalResourceLoad::CheckMediaAvailability() {
    const unsigned char present = file::Exists(Text(NFS_AT(rdata_008A9014))) != 0;
    if (replay::CaptureState() != 0u) {
        replay::JoylogBuffer::AddData(
            replay::CaptureBuffer(), present, 8, 1u);
    } else if (replay::PlaybackState() != 0u) {
        const unsigned char opened = input::GetData_660100(8u, 1u) != 0u ? 1u : 0u;
        if (opened != present) {
            ::nfs::platform::BreakIntoDebugger();
        }
    }
}

unsigned GlobalResourceLoad::LoadFrontendAttributes(unsigned (&scratch)[2]) {
    void* const image = file::ReadWhole(
        Text(NFS_AT(rdata_008A8FCC)), reinterpret_cast<int*>(&scratch[1]), 0x1000u);
    Global<unsigned char>(NFS_AT(bss_009258B0)) = 1u;
    scratch[0] = NFS_AT(frontEndAttributeChunkBaseTable);
    attrib::DatabaseFlush(::nfs::attrib::CurrentDatabase());
    // Native reads the previous allocator context after the first flush.
    // A null previous context is deliberately not restored on this path.
    memory::Allocator* const previous = memory::CurrentAttributeAllocatorSlot();
    memory::CurrentAttributeAllocatorSlot() = reinterpret_cast<memory::Allocator*>(&scratch[0]);
    unsigned reply = CodeAt<LoadVault>(0x00664430u)(
        image, NFS_AT(rdata_008A8FC0), NFS_AT(bss_009258AC), 0x40u);
    Global<unsigned>(NFS_AT(bss_009258A8)) = reply;
    if (previous != nullptr) {
        reply = FlushAllocatorContext(::nfs::attrib::CurrentDatabase(), reply);
        memory::CurrentAttributeAllocatorSlot() = previous;
    }
    return ReleaseFrontendImage(image, reply);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00664780, nfs::init::GlobalResourceLoad::LoadGlobalChunks);
NFS_DIAGNOSTIC_CODE(0x00664780, nfs::init::GlobalResourceLoad::LoadGlobalChunks);
