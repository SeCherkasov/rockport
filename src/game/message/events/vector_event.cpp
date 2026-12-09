#include "core/original_data/shared/text_tokens.h"
#include "game/message/events/vector_event.h"
#include "game/message/events/arena.h"

#include "core/hash.h"
#include "core/hook.h"
#include "game/camera/controllers/camera_moment_messages.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}
namespace nfs::message {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& WordAt(void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(base) + offset);
}
struct Quad { unsigned word[4]; };
Quad ReadQuad(VectorEvent* self, unsigned offset) {
    Quad result;
    for (unsigned i = 0; i != 4; ++i) result.word[i] = WordAt(self, offset + i * 4);
    return result;
}
struct DispatchState {
    VectorEvent* self;
    unsigned initialKey;
    camera::GamePlayMomentMessage message;
};

void BuildAndDeliver(void* payload) {
    auto& state = *static_cast<DispatchState*>(payload);
    VectorEvent* const self = state.self;
    if (state.initialKey == 0) {
        const unsigned name = WordAt(self, 0x3c);
        if (name != 0) WordAt(self, 0x40) = HashString(reinterpret_cast<const char*>(name));
    }
    const unsigned kind = HashString_5cc240(reinterpret_cast<const char*>(NFS_AT(momentStreamEventToken)));
    const unsigned value = WordAt(self, 0x38);
    const unsigned key = WordAt(self, 0x40);
    const Quad third = ReadQuad(self, 0x28);
    const Quad second = ReadQuad(self, 0x18);
    const Quad first = ReadQuad(self, 0x08);
    auto* const built = state.message.ConstructFromQuads(
        first.word, second.word, third.word, value, key);
    built->subject = kind;
    frontend::Hermes_Message_Deliver(built);
}
void RestoreBase(void* payload) {
    // Handler876FC8/info8D9DCC: state0 -> -1, action876FC0 -> Store61FEF0.
    QueuedEvent::ResetBaseStorage(static_cast<DispatchState*>(payload)->self);
}
} // namespace

VectorEvent* VectorEvent::Initialize(const Payload& payload) {
    // Borrow the native formal packet: the first twelve cells are read only
    // immediately before their corresponding stores, not snapshotted up front.
    const volatile Payload& source = payload;
    for (unsigned i = 0; i != 12; ++i) WordAt(this, 8 + i * 4) = source.word[i];
    const unsigned value = source.word[12];
    const unsigned name = source.word[13];
    WordAt(this, 0x38) = value;
    const unsigned key = source.word[14];
    WordAt(this, 4) = 0x50;
    WordAt(this, 0) = NFS_AT(rdata_008A6E54,
        __builtin_offsetof(::nfs::copy::Rdata_008A6E54, field_08));
    WordAt(this, 0x3c) = name;
    WordAt(this, 0x40) = key;
    return this;
}

VectorEvent* NFS_THISCALL VectorEvent::ConstructStorage(VectorEvent* self, Payload payload) {
    return self->Initialize(payload);
}

void VectorEvent::Destroy() {
    WordAt(this, 0) = NFS_AT(rdata_008A6E54,
        __builtin_offsetof(::nfs::copy::Rdata_008A6E54, field_08));
    DispatchState state;
    state.self = this;
    state.initialKey = WordAt(this, 0x40);
    // The public frame owns the message through delivery and base cleanup.
    platform::RunWithRuntimeCleanup(BuildAndDeliver, RestoreBase, &state);
}
void NFS_THISCALL VectorEvent::DestroyStorage(VectorEvent* self) {
    self->Destroy();
}
} // namespace nfs::message

NFS_BIND_CODE(0x006227d0, nfs::message::VectorEvent::ConstructStorage);
NFS_DIAGNOSTIC_CODE(0x006227d0, nfs::message::VectorEvent::ConstructStorage);
NFS_BIND_CODE(0x00622860, nfs::message::VectorEvent::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00622860, nfs::message::VectorEvent::DestroyStorage);
