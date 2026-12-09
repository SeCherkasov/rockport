#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/text/sillytexturestreamermanager.h"
#include "game/world/roads/trackstreamer.h"
#include "core/hook.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/string/string.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void MarkSubtree(void* node);
void ClearSubtree(void* node);
void SetField24_515b90(void* node, unsigned value);
void NFS_THISCALL MarkPackagesDirty_525a00(void* registry);
}

namespace nfs::frontend {
namespace {
// Each bridge keeps its target's physical packet and exposes only terminal EAX.
// These are raw compatibility replies, not new provider result contracts.
__attribute__((naked, noipa)) unsigned MarkSubtreeReply(void*) {
    asm volatile("jmp %P[target]\n\t"
                 : : [target] "i"(&MarkSubtree) : "memory");
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL CompleteLoadReply(
    SillyTextureStreamerManager*) {
    asm volatile("jmp %P[target]\n\t"
                 : : [target] "i"(&SillyTextureStreamerManager::CompleteLoad) : "memory");
}

__attribute__((naked, noipa)) unsigned SubmitTexturesReply(
    const unsigned*, int, file::StreamingSlotDoneFn*, void*, int) {
    asm volatile("jmp %P[target]\n\t"
                 : : [target] "i"(&file::StreamEntryRequests::LoadTextures) : "memory");
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL MarkPackagesDirtyReply(void*) {
    asm volatile("jmp %P[target]\n\t"
                 : : [target] "i"(&MarkPackagesDirty_525a00) : "memory");
}

volatile unsigned char& StreamerReservation() {
    return static_cast<volatile ::nfs::world::TrackStreamer&>(::nfs::world::TrackStreamer::Current()).field_2b1;
}
}

volatile TextureStreamSlot& SillyTextureStreamerManager::SlotAt(
    SillyTextureStreamerManager* self, unsigned index) {
    // Preserve the native DWORD index arithmetic without inventing a range gate.
    return *reinterpret_cast<volatile TextureStreamSlot*>(
        reinterpret_cast<unsigned>(self) + 0x100u + index * 12u);
}

SillyTextureStreamerManager* SillyTextureStreamerManager::InitializeBody(
    SillyTextureStreamerManager* self, const char* packageName) {
    str::CopyN(self->packageName, packageName, 0x100u);
    typedef unsigned Word __attribute__((may_alias));
    auto* cursor = reinterpret_cast<volatile Word*>(&self->slots[0]);
    for (unsigned remaining = 12; remaining != 0; --remaining) {
        *cursor++ = 0;
    }
    auto* const fields = static_cast<volatile SillyTextureStreamerManager*>(self);
    fields->inFlight = -1;
    fields->loading = 1;
    fields->packStarted = 0;
    StreamerReservation() = 1;
    // Existing scheduler seam: size, raw callback address and context words.
    // Its provider algorithm and callback ownership remain outside this owner.
    using Reserve = void NFS_THISCALL(void*, unsigned, unsigned, void*);
    CodeAt<Reserve>(0x00731040u)(&::nfs::world::TrackStreamer::Current(),
                               0x300000u, reinterpret_cast<unsigned>(&BeginPackLoad), self);
    return self;
}

unsigned SillyTextureStreamerManager::BeginPackLoadBody(
    SillyTextureStreamerManager* self) {
    static_cast<volatile SillyTextureStreamerManager*>(self)->packStarted = 1;
    // Keep the pre-existing four-word pack-load seam and opaque native reply.
    // No success meaning or wider provider signature is inferred here.
    using LoadPack = int(const void*, unsigned, unsigned, unsigned);
    unsigned reply = static_cast<unsigned>(CodeAt<LoadPack>(0x00507dc0u)(
        self, reinterpret_cast<unsigned>(&DispatchCompletion),
        reinterpret_cast<unsigned>(self), 0u));
    asm volatile("" : "+a"(reply) : : "memory");
    return reply;
}

unsigned SillyTextureStreamerManager::LoadFromCells(
    SillyTextureStreamerManager* self, volatile unsigned& valueCell,
    volatile unsigned& nodeCell) {
    unsigned index = 0;
    while (SlotAt(self, index).value != nullptr) {
        ++index;
        if (index == 4) {
            return index;
        }
    }
    volatile TextureStreamSlot& slot = SlotAt(self, index);
    const unsigned value = valueCell;
    slot.value = reinterpret_cast<void*>(value);
    // Native 56A8B2 reads original S+8 after publishing the value, even if aliased.
    void* const node = reinterpret_cast<void*>(nodeCell);
    slot.node = node;
    unsigned reply = MarkSubtreeReply(node);
    const unsigned char loading =
        static_cast<volatile SillyTextureStreamerManager*>(self)->loading;
    // Native MOV AL preserves the incidental upper 24 bits from MarkSubtree.
    reply = (reply & 0xffffff00u) | loading;
    if (loading == 0) {
        reply = CompleteLoadReply(self);
    }
    return reply;
}

void SillyTextureStreamerManager::FinishInFlight(
    SillyTextureStreamerManager* self, unsigned index) {
    volatile TextureStreamSlot& slot = SlotAt(self, index);
    const unsigned value = reinterpret_cast<unsigned>(slot.value);
    void* const node = slot.node;
    SetField24_515b90(node, value);
    void* const currentNode = slot.node;
    ClearSubtree(currentNode);
    slot.completed = 1;
    static_cast<volatile SillyTextureStreamerManager*>(self)->inFlight = -1;
}

unsigned SillyTextureStreamerManager::CompleteFromCell(
    SillyTextureStreamerManager* self, volatile unsigned& scratch) {
    auto* const fields = static_cast<volatile SillyTextureStreamerManager*>(self);
    const int inFlight = fields->inFlight;
    fields->loading = 0;
    if (inFlight >= 0) {
        FinishInFlight(self, static_cast<unsigned>(inFlight));
    }
    for (unsigned index = 0; index != 4; ++index) {
        volatile TextureStreamSlot& slot = SlotAt(self, index);
        void* const value = slot.value;
        if (value != nullptr && slot.completed == 0) {
            fields->loading = 1;
            fields->inFlight = static_cast<int>(index);
            scratch = reinterpret_cast<unsigned>(slot.value);
            return SubmitTexturesReply(
                const_cast<const unsigned*>(&scratch), 1, &DispatchCompletion, self, 7);
        }
    }
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    return MarkPackagesDirtyReply(registry);
}

unsigned SillyTextureStreamerManager::UnloadFromCell(
    SillyTextureStreamerManager* self, volatile unsigned& scratch) {
    auto* const fields = static_cast<volatile SillyTextureStreamerManager*>(self);
    if (fields->packStarted == 0) {
        world::WaitForTrackLoading(&::nfs::world::TrackStreamer::Current());
    }
    file::StreamedTextureBindings::WaitForPack(nullptr);
    for (unsigned index = 0; index != 4; ++index) {
        void* const value = SlotAt(self, index).value;
        if (value != nullptr) {
            scratch = reinterpret_cast<unsigned>(value);
            file::StreamPackEntryResidency::ReleaseTextureReferences(
                const_cast<const unsigned*>(&scratch), 1);
        }
    }
    const int reply = file::StreamPackLifetime::ReleaseTexture(self->packageName);
    StreamerReservation() = 0;
    return static_cast<unsigned>(reply);
}

__attribute__((naked)) unsigned SillyTextureStreamerManager::BeginPackLoad(void*) {
    asm volatile(
        "pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&BeginPackLoadBody) : "memory");
}

__attribute__((naked)) SillyTextureStreamerManager* NFS_THISCALL
SillyTextureStreamerManager::Initialize(SillyTextureStreamerManager*, const char*) {
    asm volatile(
        "pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t"
        : : [body] "i"(&InitializeBody) : "memory");
}

__attribute__((naked)) void NFS_THISCALL SillyTextureStreamerManager::Load(
    SillyTextureStreamerManager*, void*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tleal 8(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8\n\t"
        : : [body] "i"(&LoadFromCells) : "memory");
}

__attribute__((naked)) void NFS_THISCALL SillyTextureStreamerManager::Unload(
    SillyTextureStreamerManager*) {
    // The native saved-ECX local is also the release callback's scratch word.
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp, %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&UnloadFromCell) : "memory");
}

__attribute__((naked)) void NFS_THISCALL SillyTextureStreamerManager::CompleteLoad(
    SillyTextureStreamerManager*) {
    // The pending key can replace this local; restore its callback-modified bits.
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp, %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&CompleteFromCell) : "memory");
}

__attribute__((naked)) void SillyTextureStreamerManager::DispatchCompletion(void*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tjmp %P[body]\n\t"
                 : : [body] "i"(&CompleteLoad) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058e5d0, nfs::frontend::SillyTextureStreamerManager::Initialize);
NFS_DIAGNOSTIC_CODE(0x0058e5d0, nfs::frontend::SillyTextureStreamerManager::Initialize);
NFS_BIND_CODE(0x0056a880, nfs::frontend::SillyTextureStreamerManager::Load);
NFS_DIAGNOSTIC_CODE(0x0056a880, nfs::frontend::SillyTextureStreamerManager::Load);
NFS_BIND_CODE(0x0056a750, nfs::frontend::SillyTextureStreamerManager::Unload);
NFS_DIAGNOSTIC_CODE(0x0056a750, nfs::frontend::SillyTextureStreamerManager::Unload);
NFS_BIND_CODE(0x0056a7c0, nfs::frontend::SillyTextureStreamerManager::CompleteLoad);
NFS_DIAGNOSTIC_CODE(0x0056a7c0, nfs::frontend::SillyTextureStreamerManager::CompleteLoad);
NFS_BIND_CODE(0x0057ada0, nfs::frontend::SillyTextureStreamerManager::DispatchCompletion);
NFS_DIAGNOSTIC_CODE(0x0057ada0, nfs::frontend::SillyTextureStreamerManager::DispatchCompletion);
NFS_BIND_CODE(0x0058c5f0, nfs::frontend::SillyTextureStreamerManager::BeginPackLoad);
NFS_DIAGNOSTIC_CODE(0x0058c5f0, nfs::frontend::SillyTextureStreamerManager::BeginPackLoad);
