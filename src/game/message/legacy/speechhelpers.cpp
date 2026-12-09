#include "core/original_data/shared/shared_float_operands.h"
#include "game/message/names/shared_message_keys.h"
#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/speech/speech_strategyflow.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::message {
}  // namespace nfs::message



// Bodies of zSpeech.obj that have no file of their own yet.

namespace nfs::message {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The message named by the hash of `text` (stringhash32, 0x005CC240) is
// built on the stack (0x00405DA0, thiscall, `ret 0x10`) with `kind` as its
// second word and delivered (Hermes::Message::Deliver, 0x0065FAF0).
void Deliver(unsigned text, unsigned kind) {
    using HashFn = unsigned(const char* text);
    using BuildFn = void* NFS_THISCALL(void* self, unsigned, unsigned,
                                       unsigned, unsigned);
    using DeliverFn = void NFS_THISCALL(void* self);
    const unsigned key =
        ::nfs::Named<HashFn>(&::nfs::HashString)(reinterpret_cast<const char*>(text));
    unsigned char storage[0x20];
    void* const message =
        ::nfs::CodeAt<BuildFn>(0x00405da0u)(storage, 0u, kind, 0u, 0u);
    At<unsigned>(message, 0x4) = key;
    ::nfs::Named<DeliverFn>(&::nfs::frontend::Hermes_Message_Deliver)(message);
}

unsigned Tick() {
    return *reinterpret_cast<const unsigned*>(NFS_AT(publishedWorldClockTicks));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00700E10, 106 bytes. thiscall, bare `ret`. While the byte at +0x10 is
// set and +0x24 is above 0x008B0E70 (`test ah,0x41` with `jne` past), the
// byte is cleared, the message of 0x00890FCC goes out with kind 0x11 and
// +0x20 takes the tick. Whenever the byte at +0x4C is set, +0x20 takes the
// tick again.
void NFS_THISCALL Expire_700e10(void* self) {
    if (At<unsigned char>(self, 0x10) != 0 &&
        At<float>(self, 0x24) >
            *reinterpret_cast<const float*>(NFS_AT(sharedFloatHalf))) {
        At<unsigned char>(self, 0x10) = 0;
        Deliver(NFS_AT(eventMessageKey), 0x11u);
        At<unsigned>(self, 0x20) = Tick();
    }
    if (At<unsigned char>(self, 0x4c) != 0) {
        At<unsigned>(self, 0x20) = Tick();
    }
}

}  // namespace nfs::message

namespace nfs::message {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using TakeFn = void NFS_THISCALL(void* self, unsigned value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00700E80, 79 bytes. thiscall, bare `ret`. The message of 0x00899B60
// goes out with kind 0, +0x20 takes the tick, the byte at +0x4C is raised
// and our slot +0x0C gets 0x14D.
void NFS_THISCALL Start_700e80(void* self) {
    Deliver(NFS_AT(rdata_00899B60), 0u);
    At<unsigned>(self, 0x20) = Tick();
    At<unsigned char>(self, 0x4c) = 1;
    using TakeFn = void NFS_THISCALL(void* self, unsigned value);
    Slot<TakeFn>(self, 0xc)(self, 0x14du);
}

}  // namespace nfs::message

namespace nfs::message {
// ---------------------------------------------------------------------------
// 0x00700F70, 84 bytes. thiscall, `ret 0x4`, the word unused. +0x138
// becomes 999; with +0x20C set, the message of 0x00890FCC goes out with
// kind 0xF; bit 0x80 of +0x54 is raised either way.
void NFS_THISCALL Finish_700f70(void* self, unsigned) {
    At<unsigned>(self, 0x138) = 999u;
    if (At<unsigned>(self, 0x20c) != 0u) {
        Deliver(NFS_AT(eventMessageKey), 0xfu);
    }
    At<unsigned>(self, 0x54) |= 0x80u;
}

}  // namespace nfs::message

namespace nfs::message {
namespace {
// 0x005CC240, stringhash32: cdecl.
using HashFn = unsigned(const char* text);

// 0x00706140, 0x007061D0 and 0x00706450: cdecl, the key by value.
using RegisterFn = void*(void* self, void* handler, unsigned name,
                         unsigned flags);

// The hash of the game's own literal at `text`, registered with `handler`
// through the registrar at `registrar`.
void* Register(unsigned registrar, void* self, unsigned handler,
               unsigned text) {
    const unsigned name = ::nfs::Named<HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(text));
    return ::nfs::CodeAt<RegisterFn>(registrar)(
        self, reinterpret_cast<void*>(handler), name, 0u);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00707EB0, 210 bytes. thiscall, bare `ret`, the answer is `self`. The
// table is 0x008B1EE0; +0x08 is -1 and +0x04, +0x0C, +0x10 and +0x24 to
// +0x38 are cleared, +0x14 to +0x20 left as they were. +0x3C and +0x40
// keep what 0x00706140 answers for the handlers 0x007048C0 and 0x00704900
// under the names at 0x00891228 and 0x00892EDC; +0x44 what 0x007061D0
// answers for 0x00700940 under 0x20D60DBF, which MSVC folded to a literal.
void* NFS_THISCALL Construct_707eb0(void* self) {
    auto* const obj = static_cast<::nfs::audio::Speech_StrategyFlow*>(self);
    obj->field_4 = 0u;
    obj->field_8 = 0xffffffffu;
    obj->field_c = 0u;
    obj->field_0 = NFS_AT(rdata_008B1D98, 0x148);
    obj->field_10 = 0u;
    obj->field_24 = 0u;
    obj->field_28 = 0u;
    obj->field_2c = 0u;
    At<unsigned>(self, 0x30) = 0u;
    At<unsigned>(self, 0x34) = 0u;
    At<unsigned>(self, 0x38) = 0u;
    obj->field_3c =
        Register(CodeAddress(0x00706140u), self, CodeAddress(0x007048c0u),
                 NFS_AT(rdata_00891228));
    obj->field_40 =
        Register(CodeAddress(0x00706140u), self, CodeAddress(0x00704900u),
                 NFS_AT(rdata_00892ED8, __builtin_offsetof(::nfs::copy::Rdata_00892ED8, field_04)));
    obj->field_44 = ::nfs::CodeAt<RegisterFn>(0x007061d0u)(self,
        CodeAddress<void*>(0x00700940u), 0x20d60dbfu, 0u);
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00700e10, nfs::message::Expire_700e10);
NFS_DIAGNOSTIC_CODE(0x00700e10, nfs::message::Expire_700e10);
NFS_BIND_CODE(0x00700e80, nfs::message::Start_700e80);
NFS_DIAGNOSTIC_CODE(0x00700e80, nfs::message::Start_700e80);
NFS_BIND_CODE(0x00700f70, nfs::message::Finish_700f70);
NFS_DIAGNOSTIC_CODE(0x00700f70, nfs::message::Finish_700f70);
NFS_BIND_CODE(0x00707eb0, nfs::message::Construct_707eb0);
NFS_DIAGNOSTIC_CODE(0x00707eb0, nfs::message::Construct_707eb0);
