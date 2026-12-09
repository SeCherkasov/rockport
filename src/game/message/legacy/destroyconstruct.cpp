#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/message/events/arena_storage.h"
#include "game/sim/object_index_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/init/events/race_nis_event.h"
#include "game/message/events/fire_event_list.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/sim/world.h"
#include "game/sim/clock.h"
#include "game/sim/scheduler.h"
#include "game/sim/system_publication.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/legacy/class_008a73e0.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::attrib {
unsigned NFS_THISCALL GMilestone_GetLocalizationTag(const void* self);;
using GMilestone_GetLocalizationTagFn = unsigned NFS_THISCALL(const void* self);;
}  // namespace nfs::attrib
// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::message {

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

// 0x005D59F0, UTL::COM::Object::_IList::Find: `ret 0x4`, thiscall.
using Find641c20Fn = void* NFS_THISCALL(void* list, unsigned key);
// A vtable slot with no stack words.
using Query641c20Fn = void* NFS_THISCALL(void* self);

// The count at 0x0092D884 says whether the owner list is live; 0x0092D87C
// holds a pointer to the pointer of its head.
constexpr auto kOwnerCount = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset); };
constexpr auto kOwnerSlot = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset); };
constexpr auto kSpanCount = [] { return ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u)); };
constexpr auto kSpanSlot = [] { return ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)); };

}  // namespace

// 0x00641C20, 233 bytes. Event constructor: vtable 0x008A7DC4, size word
// 0x10 at +0x04, the milestone at +0x08. With the owner list empty the
// original reads through a null head (0x00641C6E: `xor ecx,ecx`, then
// `mov edx,[ecx]`); that read is kept. The object found under key
// 0x005650B0 gets a 0x40-byte text built with bSNPrintf (0x004647E0) from
// the fixed string 0xFB197367 and the milestone's own tag, through slot
// 0x04 with five more words. The milestone is then handed to the static
// object at 0x0091D3D8 (0x0056A500). Thiscall, `ret 0x4`, answers self.
using Tag641c20Fn = unsigned NFS_THISCALL(void* milestone);
using Hash641c20Fn = unsigned NFS_THISCALL(void* holder, unsigned key);
using Text641c20Fn = const char*(unsigned key);
using Format641c20Fn = int(char*, int, const char*, ...);
using Post641c20Fn = void NFS_THISCALL(void* self, const char* text,
                                       unsigned zero0, unsigned kind,
                                       unsigned zero1, unsigned zero2,
                                       unsigned four);
using Hand641c20Fn = void NFS_THISCALL(void* self, void* milestone);

void* NFS_THISCALL Construct_641c20(void* self, void* milestone) {
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7DC4);
    At<void*>(self, 0x8) = milestone;
    void* const head = Global<unsigned>(NFS_LOCATION_ADDRESS(kOwnerCount)) != 0u
                           ? *Global<void**>(NFS_LOCATION_ADDRESS(kOwnerSlot))
                           : ::nfs::Opaque<void*>(nullptr);
    void* const owner = Slot<Query641c20Fn>(head, 0x20)(head);
    if (owner != nullptr) {
        void* const sink = ::nfs::Named<Find641c20Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(owner, 0x4), CodeAddress(0x005650b0u));
        if (sink != nullptr) {
            char text[0x40];
            const unsigned tag = ::nfs::Named<::nfs::attrib::GMilestone_GetLocalizationTagFn>(&::nfs::attrib::GMilestone_GetLocalizationTag)(
                At<void*>(self, 0x8));
            const unsigned key = ::nfs::CodeAt<Hash641c20Fn>(0x0057fe40u)(
                NFS_OBJ(bss_0091CF90, .field_00), tag);
            const char* const named =
                ::nfs::CodeAt<Text641c20Fn>(0x0056bc60u)(key);
            const char* const fixed =
                ::nfs::CodeAt<Text641c20Fn>(0x0056bc60u)(0xfb197367u);
            ::nfs::Named<Format641c20Fn>(&::nfs::memory::Format_4647e0)(
                text, 0x40, reinterpret_cast<const char*>(NFS_AT(twoLineTextFormat)),
                fixed, named);
            Slot<Post641c20Fn>(sink, 0x4)(sink, text, 0u, 0x8ab83edbu, 0u,
                                          0u, 4u);
        }
    }
    ::nfs::CodeAt<Hand641c20Fn>(0x0056a500u)(
        &::nfs::frontend::CurrentPursuitData(), At<void*>(self, 0x8));
    return self;
}

// 0x00641E20, 111 bytes. Destructor: vtable 0x008A734C, then, when the
// span list is live and its head is set, the object found under key
// 0x00620250 gets slot 0x08 with 0; the base vtable 0x008A66F8 goes back.
// Thiscall, bare `ret`.
using Drop641e20Fn = void NFS_THISCALL(void* self, unsigned flag);

void NFS_THISCALL Destroy_641e20(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7334, __builtin_offsetof(::nfs::copy::Rdata_008A7334, field_18));
    if (Global<unsigned>(NFS_LOCATION_ADDRESS(kSpanCount)) != 0u) {
        void* const head = *Global<void**>(NFS_LOCATION_ADDRESS(kSpanSlot));
        if (head != nullptr) {
            void* const found = ::nfs::Named<Find641c20Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(head, 0x4), CodeAddress(0x00620250u));
            if (found != nullptr) {
                Slot<Drop641e20Fn>(found, 0x8)(found, 0u);
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

// 0x00641EC0, 238 bytes. Destructor: vtable 0x008A7430. With the span list
// live and its head set, the object found under key 0x00620250 gets slot
// 0x0C with two vectors. Slot 0x04 of the head is called first either
// way. With nothing at +0x08 the pair is rows 3 and 2 of the 4x4 matrix
// that slot 0x64 of the head's answer fills; otherwise, with an object at
// +0x0C, it is that object's +0x30 raised by the float at 0x0089096C
// (rounded, `fstp` at 0x00641F6D) and its +0x20. Base vtable 0x008A66F8
// last. Thiscall, bare `ret`.
using Pair641ec0Fn = void NFS_THISCALL(void* self, const void* first,
                                       const void* second);
using Matrix641ec0Fn = void NFS_THISCALL(void* self, void* matrix);

void NFS_THISCALL Destroy_641ec0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7418, __builtin_offsetof(::nfs::copy::Rdata_008A7418, field_18));
    if (Global<unsigned>(NFS_LOCATION_ADDRESS(kSpanCount)) != 0u) {
        void* const head = *Global<void**>(NFS_LOCATION_ADDRESS(kSpanSlot));
        if (head != nullptr) {
            void* const target = ::nfs::Named<Find641c20Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(head, 0x4), CodeAddress(0x00620250u));
            if (target != nullptr) {
                void* const body = Slot<Query641c20Fn>(head, 0x4)(head);
                if (At<void*>(self, 0x8) == nullptr) {
                    unsigned char matrix[0x40];
                    Slot<Matrix641ec0Fn>(body, 0x64)(body, matrix);
                    Slot<Pair641ec0Fn>(target, 0xc)(target, matrix + 0x30,
                                                    matrix + 0x20);
                } else {
                    void* const source = At<void*>(self, 0xc);
                    if (source != nullptr) {
                        unsigned position[3];
                        unsigned facing[3];
                        position[0] = At<unsigned>(source, 0x30);
                        volatile float raised =
                            At<float>(source, 0x34) +
                            NFS_OBJ(sharedUnitAndBaseInterface, .unity);
                        const float rounded = raised;
                        __builtin_memcpy(&position[1], &rounded, 4);
                        position[2] = At<unsigned>(source, 0x38);
                        facing[0] = At<unsigned>(source, 0x20);
                        facing[1] = At<unsigned>(source, 0x24);
                        facing[2] = At<unsigned>(source, 0x28);
                        Slot<Pair641ec0Fn>(target, 0xc)(target, position,
                                                        facing);
                    }
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

// 0x00641FE0, 212 bytes. EShowMilestones constructor: vtable 0x008A7DCC,
// size word 0x10, the argument at +0x08. GPS_Disengage (0x0041ACE0) first.
// The owner head is read through null when the list is empty, as at
// 0x00642031. Slot 0x04 of the head answers the player; under it the
// object of key 0x004040E0, and under that the one of 0x004037E0. Slot
// 0xAC of the first, then slot 0xA0 of what it answers, and 0x0056A440 on
// the static object at 0x0091D3D8 takes the three. Last, package
// 0x00897228 is queued on the FE engine at 0x0091CADC (0x005257F0).
// Thiscall, `ret 0x4`, answers self.
using Plain641fe0Fn = void* ();
using Record641fe0Fn = void NFS_THISCALL(void* self, void* item,
                                         void* found, unsigned value);
using Push641fe0Fn = void NFS_THISCALL(void* self, const char* name,
                                       unsigned a, unsigned b, unsigned c);

void* NFS_THISCALL Construct_641fe0(void* self, unsigned value) {
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7DC4, 0x8);
    At<unsigned>(self, 0x8) = value;
    ::nfs::CodeAt<Plain641fe0Fn>(0x0041ace0u)();
    void* const head = Global<unsigned>(NFS_LOCATION_ADDRESS(kOwnerCount)) != 0u
                           ? *Global<void**>(NFS_LOCATION_ADDRESS(kOwnerSlot))
                           : ::nfs::Opaque<void*>(nullptr);
    void* const player = Slot<Query641c20Fn>(head, 0x4)(head);
    if (player != nullptr) {
        void* const outer = ::nfs::Named<Find641c20Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(player, 0x4), CodeAddress(0x004040e0u));
        if (outer != nullptr) {
            void* const inner = ::nfs::Named<Find641c20Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(outer, 0x4), CodeAddress(0x004037e0u));
            void* const holder = Slot<Query641c20Fn>(outer, 0xac)(outer);
            if (holder != nullptr) {
                void* const item =
                    Slot<Query641c20Fn>(holder, 0xa0)(holder);
                ::nfs::CodeAt<Record641fe0Fn>(0x0056a440u)(
                    &::nfs::frontend::CurrentPursuitData(), item, inner,
                    At<unsigned>(self, 0x8));
            }
        }
    }
    ::nfs::frontend::ScreenPackageStack::PushAs<Push641fe0Fn>(
        NFS_OBJ(publishedFrontendController),
        reinterpret_cast<const char*>(NFS_AT(rdata_00897228)), 0u, 0u, 0u);
    return self;
}

// 0x006424E0, 157 bytes. Destructor: vtable 0x008A76A4. The head is the
// first owner when +0x08 is clear, the last (0x00642533, index count - 1)
// otherwise; no owners, no head. Slot 0x04 of the head answers the player,
// the object of key 0x004040E0 under it gets slot 0xD0 with +0x0C. Base
// vtable 0x008A66F8 last. Thiscall, bare `ret`.
using Hand6424e0Fn = void NFS_THISCALL(void* self, unsigned value);

void NFS_THISCALL Destroy_6424e0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7690, __builtin_offsetof(::nfs::copy::Rdata_008A7690, field_14));
    void* head = nullptr;
    const unsigned count = Global<unsigned>(NFS_LOCATION_ADDRESS(kOwnerCount));
    if (At<unsigned>(self, 0x8) == 0u) {
        if (count != 0u) {
            head = Global<void**>(NFS_LOCATION_ADDRESS(kOwnerSlot))[0];
        }
    } else if (count != 0u) {
        head = Global<void**>(NFS_LOCATION_ADDRESS(kOwnerSlot))[count - 1u];
    }
    if (head != nullptr) {
        void* const player = Slot<Query641c20Fn>(head, 0x4)(head);
        if (player != nullptr) {
            void* const found = ::nfs::Named<Find641c20Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(player, 0x4), CodeAddress(0x004040e0u));
            if (found != nullptr) {
                Slot<Hand6424e0Fn>(found, 0xd0)(found,
                                                At<unsigned>(self, 0xc));
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

// 0x00642F60, 110 bytes. Schedule::RemoveTask: looks for the node whose
// +0x18 is `task` in the eight lists at +0x08 (each with its sentinel at
// +0x04). Found: the node is unlinked, its 0x1C bytes go back to gFastMem
// (0x005D0370 on 0x00925B30) and the list's count at +0x08 drops; al = 1.
// Not found: al = 0. Thiscall, `ret 0x4`.

// The bump arena for events: 0x00920390 holds the next free byte.
constexpr auto kBump643d50 = [] { return ::nfs::message::EventArenaCursorAddress(); };

// 0x00643D50, 125 bytes. Destructor: vtable 0x008A7B20. A 0x30-byte event
// is taken from the bump arena (no bound check) and, when the arena was
// set, built in place by 0x00640F00 with (0, +0x08, 0x008A7D78, 0, 0,
// 0x00890978, 0x00890978). Base vtable 0x008A66F8 last. Thiscall, bare
// `ret`.

void NFS_THISCALL Destroy_643d50(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7B00, 0x20);
    unsigned char* const event = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kBump643d50));
    Global<unsigned char*>(NFS_LOCATION_ADDRESS(kBump643d50)) = event + 0x30;
    if (event != nullptr) {
        const void* const zero = reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel));
        ::nfs::init::RaceNISEvent::ConstructEntry(
            reinterpret_cast<::nfs::init::RaceNISEvent*>(event), nullptr,
            reinterpret_cast<const char*>(At<unsigned>(self, 0x8)),
            reinterpret_cast<const char*>(NFS_AT(introEventToken)), 0u, 0u,
            static_cast<const char*>(zero), static_cast<const char*>(zero));
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

// 0x00643E60, 225 bytes. Destructor: vtable 0x008A73E0. With +0x18 set
// the task +0x10 is simply removed from the schedule at [0x009203B0]+4
// (0x00642F60). Otherwise nothing happens while the sim state is 4 or the
// sim time is below +0x14 (`test ah,0x1; jne` at 0x00643EB6: below or
// unordered skips). Past that, a 0x20-byte event (vtable 0x008A7C20,
// size 0x20, list +0x0C, two zero words) is bumped from the arena, the
// list fired when present (0x00633F40), the task removed, and the 0x18
// bytes at +0x08 go back to gFastMem. Base vtable 0x008A66F8 last.
// Thiscall, bare `ret`.
using Time643e60Fn = float();
using Remove643e60Fn = bool NFS_THISCALL(void* self, unsigned task);

void NFS_THISCALL Destroy_643e60(void* self) {
    auto* const obj = static_cast<Class_008A73E0*>(self);
    obj->field_0 = NFS_AT(rdata_008A73D0, __builtin_offsetof(::nfs::copy::Rdata_008A73D0, field_10));
    bool remove = true;
    if (obj->field_18 == 0u) {
        remove = false;
        if (::nfs::sim::SimulationWorld::CurrentState() != 4 &&
            ::nfs::sim::SimulationClock::ElapsedSeconds() >=
                At<float>(self, 0x14)) {
            remove = true;
            unsigned char* const event = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kBump643d50));
            Global<unsigned char*>(NFS_LOCATION_ADDRESS(kBump643d50)) = event + 0x20;
            if (event != nullptr) {
                void* const list = At<void*>(self, 0xc);
                FireEventListEvent::InitializeImmediate(
                    reinterpret_cast<FireEventListEvent*>(event), list);
            }
        }
    }
    if (remove) {
        ::nfs::CodeAt<Remove643e60Fn>(0x00642f60u)(
            ::nfs::sim::SchedulerPublication()->workers[1],
            obj->field_10);
        void* const block = At<void*>(self, 0x8);
        if (block != nullptr) {
            ::nfs::memory::FastMemFree(
                ::nfs::memory::kFastMem, block, 0x18u,
                nullptr);
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00641c20, nfs::message::Construct_641c20);
NFS_DIAGNOSTIC_CODE(0x00641c20, nfs::message::Construct_641c20);
NFS_BIND_CODE(0x00641e20, nfs::message::Destroy_641e20);
NFS_DIAGNOSTIC_CODE(0x00641e20, nfs::message::Destroy_641e20);
NFS_BIND_CODE(0x00641ec0, nfs::message::Destroy_641ec0);
NFS_DIAGNOSTIC_CODE(0x00641ec0, nfs::message::Destroy_641ec0);
NFS_BIND_CODE(0x00641fe0, nfs::message::Construct_641fe0);
NFS_DIAGNOSTIC_CODE(0x00641fe0, nfs::message::Construct_641fe0);
NFS_BIND_CODE(0x006424e0, nfs::message::Destroy_6424e0);
NFS_DIAGNOSTIC_CODE(0x006424e0, nfs::message::Destroy_6424e0);
NFS_BIND_CODE(0x00643d50, nfs::message::Destroy_643d50);
NFS_DIAGNOSTIC_CODE(0x00643d50, nfs::message::Destroy_643d50);
NFS_BIND_CODE(0x00643e60, nfs::message::Destroy_643e60);
NFS_DIAGNOSTIC_CODE(0x00643e60, nfs::message::Destroy_643e60);
