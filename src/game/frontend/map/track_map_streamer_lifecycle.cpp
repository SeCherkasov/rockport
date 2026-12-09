#include "game/runtime/flow/manager.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/world/roads/trackstreamer.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/frontend/language/language_services.h"
#include <bit>
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape5 {
unsigned DispatchTrackMapLoaded(void*);
}
namespace nfs::sweep07 {
void NFS_THISCALL InitPairField(void*, unsigned short, unsigned);
}
namespace nfs::str {
unsigned HashFormatted(const char*, ...);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::frontend {
void MarkSubtree(void*);
void ClearSubtree(void*);
unsigned NFS_THISCALL NameHash_510ac0(void*);

namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Only the prefix read by these three bodies is described here. Pair-field
// storage stays with its existing constructor and transform operations.
struct __attribute__((may_alias)) TrackMapState {
    void* table;
    unsigned char packageReady;
    unsigned char unk_05;
    unsigned char requestPending;
    unsigned char reservationActive;
    unsigned requestContext;
    void* record;
    void* page;
    unsigned textureKey;
    unsigned unlockSlot;
    unsigned char position[0x58];
    unsigned char scale[0x58];
    unsigned char autoReflow;
};
static_assert(offsetof(TrackMapState, requestContext) == 8);
static_assert(offsetof(TrackMapState, record) == 0xc);
static_assert(offsetof(TrackMapState, page) == 0x10);
static_assert(offsetof(TrackMapState, textureKey) == 0x14);
static_assert(offsetof(TrackMapState, unlockSlot) == 0x18);
static_assert(offsetof(TrackMapState, position) == 0x1c);
static_assert(offsetof(TrackMapState, scale) == 0x74);
static_assert(offsetof(TrackMapState, autoReflow) == 0xcc);

volatile TrackMapState& State(UITrackMapStreamer* self) {
    return *reinterpret_cast<volatile TrackMapState*>(self);
}

template<class T>
volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(object) + offset);
}

unsigned char* Position(UITrackMapStreamer* self) {
    return reinterpret_cast<unsigned char*>(self) + 0x1c;
}

unsigned char* Scale(UITrackMapStreamer* self) {
    return reinterpret_cast<unsigned char*>(self) + 0x74;
}

// These physical tail boundaries expose only the original opaque EAX bits.
// Their argument packets are the existing providers' declared packets; no
// success/result interpretation is added to those void APIs.
__attribute__((naked, noipa)) unsigned MarkPageReply(void*) {
    asm volatile("jmp %P0" : : "i"(&MarkSubtree) : "memory");
}

__attribute__((naked, noipa)) unsigned ClearPageReply(void*) {
    asm volatile("jmp %P0" : : "i"(&ClearSubtree) : "memory");
}

__attribute__((naked, noipa)) unsigned SubmitMapReply(
    const unsigned*, int, file::StreamingSlotDoneFn*, void*, int) {
    asm volatile("jmp %P0" : : "i"(&file::StreamEntryRequests::LoadTextures)
                 : "memory");
}

file::StreamingSlotDoneFn* MapCompletion() {
    return reinterpret_cast<file::StreamingSlotDoneFn*>(
        &::nfs::shape5::DispatchTrackMapLoaded);
}

}  // namespace

void UITrackMapStreamer::InitializeTransforms(UITrackMapStreamer* self) {
    auto* const position = Position(self);
    auto* const scale = Scale(self);
    sweep07::InitPairField(position, 1, 0x3f800000u);
    sweep07::InitPairField(scale, 1, 0x3f800000u);
    State(self).autoReflow = 1;
    Field<unsigned>(position, 0x24) = 0x3f800000u;
    Field<unsigned>(position, 0x50) = 0x3f800000u;
    Field<unsigned>(scale, 0x24) = 0x3f800000u;
    Field<unsigned>(scale, 0x50) = 0x3f800000u;
    Field<unsigned short>(position, 0x2a) = 0;
    Field<unsigned short>(position, 0x56) = 0;
    Field<unsigned short>(scale, 0x2a) = 0;
    Field<unsigned short>(scale, 0x56) = 0;

    const bool sameX = Field<unsigned>(position, 8) == 0x3f800000u;
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CA30)) = self;
    Field<unsigned>(position, 0) = 0x3f800000u;
    if (!sameX) {
        Field<unsigned short>(position, 0x28) = 2;
    }
    const bool sameY = Field<unsigned>(position, 0x34) == 0x3f800000u;
    Field<unsigned>(position, 0x2c) = 0x3f800000u;
    if (!sameY) {
        Field<unsigned short>(position, 0x54) = 2;
    }
}

void UITrackMapStreamer::StartPackageReservation(UITrackMapStreamer* self) {
    auto& state = State(self);
    state.requestContext = 0;
    state.unk_05 = 0;
    const unsigned char active = NFS_OBJ(publishedGameFlow, .state) == 6u;
    state.reservationActive = active;
    if (active != 0) {
        state.requestContext = 7;
        Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1)) = 1;
        CodeAt<void NFS_THISCALL(void*, unsigned, void*, void*)>(0x00731040u)(
            &::nfs::world::TrackStreamer::Current(), 0x300000u,
            CodeAddress<void*>(0x0055a260u), self);
    } else {
        CodeAt<void(const void*, void*, void*, unsigned)>(0x00507dc0u)(
            reinterpret_cast<const void*>(NFS_AT(rdata_0089B128)),
            CodeAddress<void*>(0x00546480u), self, 0);
    }
}

UITrackMapStreamer* UITrackMapStreamer::ConstructBody(UITrackMapStreamer* self) {
    auto& state = State(self);
    state.table = reinterpret_cast<void*>(NFS_AT(rdata_0089B128, 0x1c));
    state.packageReady = 0;
    state.requestPending = 0;
    state.record = nullptr;
    state.page = nullptr;
    state.textureKey = 0;
    InitializeTransforms(self);
    StartPackageReservation(self);
    return self;
}

unsigned UITrackMapStreamer::AttachFromCells(UITrackMapStreamer* self,
                                             volatile unsigned* incoming) {
    // Native546400 holds tag and record before publishing tag. Its subtree
    // read is later, so it may observe that store through an incoming alias.
    const unsigned tag = incoming[3];
    void* const record = reinterpret_cast<void*>(incoming[0]);
    auto& state = State(self);
    state.unlockSlot = tag;
    void* const page = reinterpret_cast<void*>(incoming[1]);
    state.record = record;
    state.page = page;
    unsigned reply = MarkPageReply(page);
    const unsigned char ready = state.packageReady;
    reply = (reply & 0xffffff00u) | ready;
    if (ready == 0) {
        return reply;
    }
    const unsigned char pending = state.requestPending;
    reply = (reply & 0xffffff00u) | pending;
    if (pending != 0) {
        return reply;
    }

    const unsigned oldKey = state.textureKey;
    incoming[3] = oldKey;
    file::StreamPackEntryResidency::ReleaseTextureReferences(
        const_cast<const unsigned*>(&incoming[3]), 1);
    file::StreamedTextureBindings::WaitForPack(
        reinterpret_cast<const void*>(NFS_AT(rdata_0089B128)));
    const unsigned name = NameHash_510ac0(self);
    const unsigned context = state.requestContext;
    state.textureKey = name;
    incoming[3] = name;
    reply = SubmitMapReply(const_cast<const unsigned*>(&incoming[3]), 1,
                           MapCompletion(), reinterpret_cast<void*>(name),
                           std::bit_cast<int>(context));
    state.requestPending = 1;
    return reply;
}

unsigned UITrackMapStreamer::SelectMapKey(UITrackMapStreamer* self) {
    auto& state = State(self);
    void* const record = state.record;
    if (record != nullptr) {
        return language::EventTextKey(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B168)), record);
    }
    const unsigned slot = state.unlockSlot;
    if (slot != 0) {
        return str::HashFormatted(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B154)),
            std::bit_cast<int>(slot));
    }
    return str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B148)));
}

unsigned UITrackMapStreamer::ReplaceMap(UITrackMapStreamer* self,
                                       volatile unsigned& current,
                                       unsigned heldCurrent, unsigned wanted) {
    // The original writes even the unchanged incoming key before release.
    current = heldCurrent;
    file::StreamPackEntryResidency::ReleaseTextureReferences(
        const_cast<const unsigned*>(&current), 1);
    auto& state = State(self);
    void* const page = state.page;
    state.textureKey = wanted;
    MarkPageReply(page);
    const unsigned key = state.textureKey;
    const unsigned context = state.requestContext;
    current = key;
    return SubmitMapReply(const_cast<const unsigned*>(&current), 1,
                           MapCompletion(), reinterpret_cast<void*>(key),
                           static_cast<int>(context));
}

unsigned UITrackMapStreamer::RefreshMap(UITrackMapStreamer* self,
                                       unsigned heldCurrent) {
    auto& state = State(self);
    void* const page = state.page;
    state.requestPending = 0;
    if (page != nullptr && Field<unsigned>(page, 0x24) != heldCurrent) {
        Field<unsigned>(page, 0x24) = heldCurrent;
        const unsigned flags = Field<unsigned>(page, 0x1c);
        Field<unsigned>(page, 0x1c) = flags | 0x2400000u;
    }
    unsigned reply = ClearPageReply(state.page);
    const unsigned char reflow = state.autoReflow;
    reply = (reply & 0xffffff00u) | reflow;
    if (reflow != 0) {
        ZoomToTrack(self);
        return PanToTrack(self);
    }
    return reply;
}

unsigned UITrackMapStreamer::SetMapFromCell(UITrackMapStreamer* self,
                                           volatile unsigned& current) {
    const unsigned wanted = SelectMapKey(self);
    // Read the original S4 only after the selection/hash callback.
    const unsigned heldCurrent = current;
    if (wanted != heldCurrent) {
        return ReplaceMap(self, current, heldCurrent, wanted);
    }
    return RefreshMap(self, heldCurrent);
}

__attribute__((naked)) UITrackMapStreamer* NFS_THISCALL
UITrackMapStreamer::Construct(UITrackMapStreamer*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&ConstructBody) : "memory");
}

__attribute__((naked)) void NFS_THISCALL UITrackMapStreamer::Attach(
    UITrackMapStreamer*, void*, void*, void*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16\n\t"
        : : [body] "i"(&AttachFromCells) : "memory");
}

__attribute__((naked)) unsigned NFS_THISCALL UITrackMapStreamer::SetMapLoaded(
    UITrackMapStreamer*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t"
        : : [body] "i"(&SetMapFromCell) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0055a280, nfs::frontend::UITrackMapStreamer::Construct);
NFS_DIAGNOSTIC_CODE(0x0055a280, nfs::frontend::UITrackMapStreamer::Construct);
NFS_BIND_CODE(0x00546400, nfs::frontend::UITrackMapStreamer::Attach);
NFS_DIAGNOSTIC_CODE(0x00546400, nfs::frontend::UITrackMapStreamer::Attach);
NFS_BIND_CODE(0x0051dbc0, nfs::frontend::UITrackMapStreamer::SetMapLoaded);
NFS_DIAGNOSTIC_CODE(0x0051dbc0, nfs::frontend::UITrackMapStreamer::SetMapLoaded);
