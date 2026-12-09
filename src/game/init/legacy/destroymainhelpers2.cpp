#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/sim/bound_interface_registry.h"
#include "game/sim/dispatcher.h"
#include "platform/debug_break.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/init/legacy/class_008a7204.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::stl {
}  // namespace nfs::stl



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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00637930. Thiscall (self), bare `ret`: the destructor behind the
// deleting wrapper 0x006400F0. Table 0x008A6714 first. When +0x1C is null
// or the word at 0x0091DD80 is two, and the key +0x20 is set, the key is
// looked up among the keyed pairs 0x0092FEB4 (count 0x0092FEBC). The found
// pair's object at +0x04 is asked through slot 0x54 for a body; with one,
// the vector +0x08..+0x10 is either handed to slot 0xA0 with zero (when
// +0x14 is set) or, when +0x18 and the frame source +0x24 are both set,
// turned by the frame 0x006200F0 spreads out of +0x24. It is scaled by what
// slot 0x18 leaves on the FPU, each product rounded, and goes to slot 0x8C.
// Every path ends on the base table 0x008A66F8; the EH frame guards only it.
using KeyedLookUpFn = void*(void* first, void* last, unsigned key);
// 0x00637D30. Thiscall (self), bare `ret`: a destructor that, between its
// own table (0x008A6974) and the base's (0x008A66F8), reports a pairing.
// The owner of key +0x44 in the keyed table at 0x0092FEB4 (count at
// 0x0092FEBC, 0x005D51F0) must exist; with kind 1 in the low three bits
// of +0x24 the partner is the owner of key +0x54. The 0x80 bytes from +0x08
// go to the frame and through 0x006F81C0; if the copy still says kind 1
// and there is a partner, exactly one of the two may answer slot 0x88 --
// that one's answer picks the handler (0x00634F00), whose slot 0x04 gets
// the copy, the answering side and the other.
using PairingBodyFn = void* NFS_THISCALL(void* self);
using PairingHandlerFn = void*(void* body);
using PairingReportFn = void NFS_THISCALL(void* handler, void* copy,
                                          void* first, void* second);

void NFS_THISCALL Destroy_637d30(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6960, __builtin_offsetof(::nfs::copy::Rdata_008A6960, field_14));
    const unsigned key = At<unsigned>(self, 0x44);
    if (key != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8, key);
        void* const owner = pair != nullptr ? At<void*>(pair, 0x4) : nullptr;
        if (owner != nullptr) {
            void* partner = nullptr;
            const unsigned other = At<unsigned>(self, 0x54);
            if ((At<unsigned char>(self, 0x24) & 7u) == 1u && other != 0u) {
                unsigned char* const start =
                    reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
                void* const found = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
                    start, start + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8, other);
                if (found != nullptr) {
                    partner = At<void*>(found, 0x4);
                }
            }
            unsigned char copy[0x80];
            ::nfs::CopyWords(copy, static_cast<unsigned char*>(self) + 0x8,
                             0x20);
            sim::SimulationDispatcher::Publish(copy);
            if ((At<unsigned char>(copy, 0x1c) & 7u) == 1u &&
                partner != nullptr) {
                void* const mine = Slot<PairingBodyFn>(owner, 0x88)(owner);
                void* const theirs =
                    Slot<PairingBodyFn>(partner, 0x88)(partner);
                void* answering = nullptr;
                void* silent = nullptr;
                void* body = nullptr;
                if (mine == nullptr) {
                    if (theirs != nullptr) {
                        answering = partner;
                        silent = owner;
                        body = theirs;
                    }
                } else if (theirs == nullptr) {
                    answering = owner;
                    silent = partner;
                    body = mine;
                }
                if (answering != nullptr && silent != nullptr) {
                    void* const handler =
                        CodeAt<PairingHandlerFn>(0x00634f00u)(body);
                    if (handler != nullptr) {
                        Slot<PairingReportFn>(handler, 0x4)(
                            handler, copy, answering, silent);
                    }
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}
// 0x00646570. Thiscall (self), bare `ret`: a destructor that, between its
// own table (0x008A7204) and the base's (0x008A66F8), delivers a stimulus.
// The owner of key +0x14 in the keyed table at 0x00920EAC (count at
// 0x00920EB4) must exist. The stimulus is +0x08, or +0x18 when +0x08 is
// the hash of the string at 0x008A7F28; its level comes from +0x10:
// 0xCC7F660A gives 0, 0x669EC6BC 1, zero and 0x102ABF91 2, 0x3C56741D 3,
// 0x936F462E 4, anything else 2 after the trap 0x0045CD20. Aimed at the
// stimulus of 0x0091DDBC the owner's slot 0x34 takes +0x0C, the time
// (0x006E8DE0), zero and the level; otherwise the system the owner's slot
// 0x28 hands out for it gets the same through 0x00645A40.
using StimulusHashFn = unsigned(const char* text);
using StimulusSystemFn = void* NFS_THISCALL(void* owner, unsigned name);
using StimulusTimeFn = float();
using StimulusSendFn = void NFS_THISCALL(void* self, unsigned stimulus,
                                         float time, int zero, int level);

void NFS_THISCALL Destroy_646570(void* self) {
    auto* const obj = static_cast<::nfs::init::Class_008A7204*>(self);
    obj->field_0 = NFS_AT(rdata_008A71EC, __builtin_offsetof(::nfs::copy::Rdata_008A71EC, field_18));
    const unsigned key = obj->field_14;
    if (key != 0u) {
        auto& clients = ::nfs::message::EventClientRegistry();
        auto* const first = reinterpret_cast<unsigned char*>(clients.data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(clients.count) * 8, key);
        void* const owner = pair != nullptr ? At<void*>(pair, 0x4) : nullptr;
        if (owner != nullptr) {
            unsigned name = obj->field_8;
            if (name == ::nfs::Named<StimulusHashFn>(&::nfs::HashString)(
                            reinterpret_cast<const char*>(NFS_AT(rdata_008A7F28)))) {
                name = obj->field_18;
            }
            int level = 2;
            switch (obj->field_10) {
            case 0xcc7f660au:
                level = 0;
                break;
            case 0x669ec6bcu:
                level = 1;
                break;
            case 0u:
            case 0x102abf91u:
                level = 2;
                break;
            case 0x3c56741du:
                level = 3;
                break;
            case 0x936f462eu:
                level = 4;
                break;
            default:
                ::nfs::platform::BreakIntoDebugger();
                break;
            }
            if (name == NFS_OBJ(sharedNullGameKey)) {
                const unsigned stimulus = obj->field_c;
                Slot<StimulusSendFn>(owner, 0x34)(
                    owner, stimulus, ::nfs::sim::SimulationClock::ElapsedSeconds(),
                    0, level);
            } else {
                void* const system =
                    Slot<StimulusSystemFn>(owner, 0x28)(owner, name);
                if (system != nullptr) {
                    const unsigned stimulus = obj->field_c;
                    ::nfs::CodeAt<StimulusSendFn>(0x00645a40u)(
                        system, stimulus,
                        ::nfs::sim::SimulationClock::ElapsedSeconds(), 0, level);
                }
            }
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00637d30, nfs::init::Destroy_637d30);
NFS_DIAGNOSTIC_CODE(0x00637d30, nfs::init::Destroy_637d30);
NFS_BIND_CODE(0x00646570, nfs::init::Destroy_646570);
NFS_DIAGNOSTIC_CODE(0x00646570, nfs::init::Destroy_646570);
