#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/physics/model_lifetime.h"
#include "game/sim/object_lists.h"
#include "game/containers/pair_range.h"
#include "game/sim/service_attachment.h"
#include "game/sim/model_object.h"
#include "game/sim/object.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/legacy/class_008a9e7c.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
unsigned NFS_THISCALL Notify_728920(void* self);;
using Notify_728920Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
unsigned Extra_66c8a0(void* instance);
}  // namespace nfs::car
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::straight {
void SwapSixWords_66f740(void* first, void* second);
}  // namespace nfs::straight
namespace nfs::world {
}  // namespace nfs::world



// Append, Construct, Destroy, Detach and others, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00672AA0, 58 bytes. With a track record at +0xF0 and the byte +0xEC
// not 1, looks up the record for its +0x2C (0x00723C90, cdecl, one word);
// a found record loses bit 0x10 of byte +0x4 and is notified (0x00728920,
// thiscall, bare `ret`); then +0xEC becomes 1 (also when nothing was
// found). thiscall, bare `ret`.
using Detach672aa0FindFn = void*(unsigned key);
using Detach672aa0NotifyFn = unsigned NFS_THISCALL (void* record);

void NFS_THISCALL Detach_672aa0(void* self) {
    void* const track = At<void*>(self, 0xf0);
    if (track == nullptr || At<unsigned char>(self, 0xec) == 1) {
        return;
    }
    void* const record =
        ::nfs::CodeAt<Detach672aa0FindFn>(0x00723c90u)(At<unsigned>(track, 0x2c));
    if (record != nullptr) {
        At<unsigned char>(record, 0x4) &= 0xef;
        ::nfs::Named<::nfs::world::Notify_728920Fn>(&::nfs::world::Notify_728920)(record);
    }
    At<unsigned char>(self, 0xec) = 1;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00672AE0, 59 bytes. Releases a pending track hold: with a record at
// +0xF0 and the byte +0xEC set, the streamer entry of the record's +0x2C
// (0x00723C90, cdecl) gets bit 0x10 of its byte +0x4 and is refreshed
// (0x00728920, thiscall), then +0xEC is cleared. thiscall with no stack
// words, `ret`.
using Release672ae0FindFn = void*(unsigned key);
using Release672ae0RefreshFn = unsigned NFS_THISCALL (void* self);

void NFS_THISCALL Release_672ae0(void* self) {
    void* const record = At<void*>(self, 0xf0);
    if (record == nullptr || At<unsigned char>(self, 0xec) == 0) {
        return;
    }
    void* const entry =
        ::nfs::CodeAt<Release672ae0FindFn>(0x00723c90u)(At<unsigned>(record, 0x2c));
    if (entry != nullptr) {
        At<unsigned char>(entry, 0x4) |= 0x10;
        ::nfs::Named<::nfs::world::Notify_728920Fn>(&::nfs::world::Notify_728920)(entry);
    }
    At<unsigned char>(self, 0xec) = 0;
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006737B0, 44 bytes. Counts entries with 0x0066C8A0 (cdecl, one word)
// and, when there are any (`jbe` on the unsigned count), answers
// 0x0066C760 (cdecl, three words, st(0) answer) for the first argument,
// count + 1 and the second argument; with none, the float at 0x00890968.
// cdecl, bare `ret`.
using Sample6737b0CountFn = unsigned(void* table);
using Sample6737b0ValueFn = long double(void* table, unsigned count,
                                        unsigned key);

long double Sample_6737b0(void* table, unsigned key) {
    const unsigned count = ::nfs::Named<Sample6737b0CountFn>(&::nfs::car::Extra_66c8a0)(table);
    if (count == 0) {
        return NFS_OBJ(sharedFloatZero);
    }
    return ::nfs::CodeAt<Sample6737b0ValueFn>(0x0066c760u)(table, count + 1, key);
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x006764F0, 65 bytes. Appends a word to one of the 0x60-byte vectors at
// the start of this object (the index picks it; vtable +0x0, data +0x4,
// capacity +0x8, size +0xC). A full vector asks its vtable slot +0xC
// (thiscall, one word: size + 1) for the new capacity and grows to it
// (0x0041AE90, thiscall, `ret 0x4`); the word is stored at the end when
// that slot address is not null, and the size counted. Thiscall,
// `ret 0x8`.
using Append6764f0Fn = unsigned NFS_THISCALL(void* self, unsigned count);
using Append6764f0GrowFn = void NFS_THISCALL(void* self, unsigned capacity);

void NFS_THISCALL Append_6764f0(void* self, unsigned value, unsigned index) {
    unsigned char* const vector =
        static_cast<unsigned char*>(self) + index * 0x60u;
    const unsigned size = At<unsigned>(vector, 0xc);
    if (size >= At<unsigned>(vector, 0x8)) {
        const unsigned capacity =
            Slot<Append6764f0Fn>(vector, 0xc)(vector, size + 1u);
        ::nfs::CodeAt<Append6764f0GrowFn>(0x0041ae90u)(vector, capacity);
    }
    unsigned* const slot = ::nfs::Opaque(
        At<unsigned*>(vector, 0x4) + At<unsigned>(vector, 0xc));
    if (slot != nullptr) {
        *slot = value;
    }
    At<unsigned>(vector, 0xc) += 1u;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00676A60, 88 bytes. Sorting network on three items: whenever
// less(b, a), less(c, b), less(b, a) answers nonzero (al), the pair is
// swapped by 0x0066F740 (cdecl, two words) in the same argument order.
// The caller 0x0067B060 ignores eax. cdecl, four words, `ret`.
using Sort676a60LessFn = bool(void* first, void* second);
using Sort676a60SwapFn = void(void* first, void* second);

void Sort3_676a60(void* a, void* b, void* c, Sort676a60LessFn* less) {
    if (less(b, a)) {
        ::nfs::Named<Sort676a60SwapFn>(&::nfs::straight::SwapSixWords_66f740)(b, a);
    }
    if (less(c, b)) {
        ::nfs::Named<Sort676a60SwapFn>(&::nfs::straight::SwapSixWords_66f740)(c, b);
    }
    if (less(b, a)) {
        ::nfs::Named<Sort676a60SwapFn>(&::nfs::straight::SwapSixWords_66f740)(b, a);
    }
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

// The 24-byte heap element, passed by value.
struct Element676bf0 {
    unsigned words[6];
};

// 0x00676AC0 -- cdecl, ten words: adjust the heap from a hole with a
// value and a predicate.
using Adjust676bf0Fn = void(Element676bf0* first, int hole, int count,
                            Element676bf0 value, unsigned predicate);

}  // namespace

// 0x00676BF0, 133 bytes. Pop-heap step for 24-byte elements: the first
// element goes to the destination and the value is sifted in from hole 0
// over the range. cdecl, ten words (the value is six of them).
void PopHeap_676bf0(Element676bf0* first, Element676bf0* last,
                    Element676bf0* destination, Element676bf0 value,
                    unsigned predicate) {
    *destination = *first;
    ::nfs::CodeAt<Adjust676bf0Fn>(0x00676ac0u)(
        first, 0,
        (reinterpret_cast<int>(last) - reinterpret_cast<int>(first)) / 24,
        value, predicate);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006778B0, 64 bytes. Runs 0x006EEC90 (thiscall, bare `ret`) and then,
// while the record at +0xBC is set and the byte at +0xB8 is too, looks
// up the entry for the record's +0x2C (0x00723C90, cdecl); a found entry
// gets bit 0x10 of its byte +0x4 and is refreshed (0x00728920, thiscall,
// bare `ret`), and the byte at +0xB8 is cleared either way. Thiscall,
// bare `ret` (vtable 0x008A9DD8 slot 10).
using Refresh6778b0Fn = void NFS_THISCALL(void* self);
// 0x00728920 answers in eax; the named seats drop it.
using Plain728920Fn = unsigned NFS_THISCALL(void* self);
using Refresh6778b0FindFn = unsigned char*(int id);

void NFS_THISCALL Refresh_6778b0(void* self) {
    ::nfs::sim::SimulationServiceAttachment::FromReleaseSubobject(self).ReleaseAll();
    void* const record = At<void*>(self, 0xbc);
    if (record == nullptr || At<unsigned char>(self, 0xb8) == 0u) {
        return;
    }
    unsigned char* const entry =
        ::nfs::CodeAt<Refresh6778b0FindFn>(0x00723c90u)(
            At<int>(record, 0x2c));
    if (entry != nullptr) {
        entry[0x4] |= 0x10u;
        ::nfs::Named<::nfs::world::Notify_728920Fn>(&::nfs::world::Notify_728920)(entry);
    }
    At<unsigned char>(self, 0xb8) = 0u;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006798A0, 34 bytes. The key of 0x00674C40 (stdcall, `ret 0x8`: the
// owner, first argument, and the index, second) binds `this` through
// 0x00674D20 (thiscall, `ret 0x4`), and `this` is the answer. thiscall,
// `ret 0x8`.
using Construct6798a0KeyFn = unsigned NFS_STDCALL(void* owner, int index);
using Construct6798a0BindFn = void* NFS_THISCALL(void* self, unsigned key);

void* NFS_THISCALL Construct_6798a0(void* self, void* owner, int index) {
    const unsigned key = CodeAt<Construct6798a0KeyFn>(0x00674c40u)(owner,
                                                                  index);
    CodeAt<Construct6798a0BindFn>(0x00674d20u)(self, key);
    return self;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067ACA0, 53 bytes. std::remove over eight-byte pairs keyed by their
// first word: finds the first pair whose key equals *value; when there is
// one, the rest is compacted by remove_copy 0x00676680 (cdecl, four words:
// found + 1, last, found, value) and its answer is the new end; otherwise
// the answer is last. Cdecl, bare `ret`.

unsigned* Remove_67aca0(unsigned* first, unsigned* last,
                        const unsigned* value) {
    if (first == last) {
        return first;
    }
    unsigned* found = first;
    while (*value != *found) {
        found += 2;
        if (found == last) {
            return found;
        }
    }
    return static_cast<unsigned*>(::nfs::containers::PairRange::CopyExceptKey(
        found + 2, last, found, value));
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067B1C0, 73 bytes. Heap pop over 24-byte elements: the last element
// is copied by value and handed with first, last - 1 (twice: range end and
// destination), the predicate word and a zero distance tag to 0x00676BF0
// (cdecl, eleven words). Cdecl, `ret`.
struct Element67b1c0 {
    unsigned words[6];
};

using PopHeap67b1c0Fn = void(Element67b1c0* first, Element67b1c0* last,
                             Element67b1c0* dest, Element67b1c0 value,
                             unsigned predicate, unsigned distance);

void PopHeap_67b1c0(Element67b1c0* first, Element67b1c0* last,
                    unsigned predicate) {
    Element67b1c0* const back = last - 1;
    ::nfs::CodeAt<PopHeap67b1c0Fn>(0x00676bf0u)(first, back, back, *back,
                                         predicate, 0);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067B3C0, 34 bytes. Every node of the ring whose sentinel is at +0x4
// (next at +0, object at +8) has its object's slot +0x8 called (thiscall,
// no words); the sentinel is read again after each call. thiscall with no
// stack words, `ret`.
using Notify67b3c0EachFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Notify_67b3c0(void* self) {
    for (void* node = At<void*>(At<void*>(self, 0x4), 0x0);
         node != At<void*>(self, 0x4); node = At<void*>(node, 0x0)) {
        void* const object = At<void*>(node, 0x8);
        Slot<Notify67b3c0EachFn>(object, 0x8)(object);
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067B4B0, 59 bytes. Answers whether the first word
// is the one at +0x74; on a match with the byte +0x40 clear, the second
// word goes to slot +0xC of the object at -0x8 and to 0x0067B390 on +0x94
// (thiscall, `ret 0x4`). thiscall, `ret 0x8`.
using Match67b4b0Fn = void NFS_THISCALL(void* self, unsigned value);

bool NFS_THISCALL Match_67b4b0(void* self, unsigned key, unsigned value) {
    if (key != At<unsigned>(self, 0x74)) {
        return false;
    }
    if (At<unsigned char>(self, 0x40) == 0) {
        void* const outer = static_cast<unsigned char*>(self) - 0x8;
        Slot<Match67b4b0Fn>(outer, 0xc)(outer, value);
        ::nfs::CodeAt<Match67b4b0Fn>(0x0067b390u)(
            static_cast<unsigned char*>(self) + 0x94, value);
    }
    return true;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067B4F0, 46 bytes. Raises the byte at +0x1C, hands the object 0x2C
// bytes below to 0x00676540 (thiscall, `ret 0x4`) on the manager at
// 0x00934D90, then closes the service at +0x5C through 0x006EEA10
// (thiscall, `ret 0x4`) on the same lower object and clears the field.
// thiscall, bare `ret`.
using Detach67b4f0RemoveFn = unsigned char NFS_THISCALL(void* self,
                                                        void* object);

void NFS_THISCALL Detach_67b4f0(void* self) {
    void* const object = static_cast<unsigned char*>(self) - 0x2c;
    At<unsigned char>(self, 0x1c) = 1;
    CodeAt<Detach67b4f0RemoveFn>(0x00676540u)(
        &::nfs::sim::VehicleListStorage(), object);
    void* const service = At<void*>(self, 0x5c);
    if (service != nullptr) {
        reinterpret_cast<::nfs::sim::SimObject*>(object)->CloseService(service);
        At<void*>(self, 0x5c) = nullptr;
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067BDA0, 43 bytes. Answers 1 only when the byte at +0xB8 is clear and
// 0x006E9FB0 (thiscall on the same object, bare `ret`) answers nonzero;
// the answer is a byte (`sete cl; mov al,cl`). thiscall, bare `ret`.
bool NFS_THISCALL IsReady_67bda0(void* self) {
    if (At<unsigned char>(self, 0xb8) != 0) {
        return false;
    }
    return sim::ModelObject::HasNoPost(static_cast<const IModel*>(self)) != 0;
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

}  // namespace

// 0x0067BE90, 234 bytes. Destructor body: restores the eight vtable words
// the constructor 0x0067BC20 wrote; when the resource holder at +0xF0 is
// set its +0x38 is cleared and, unless byte +0xEC is already 1, the
// resource found for holder +0x2C (0x00723C90, cdecl) loses flag 0x10 in
// byte +0x04 and is retired (0x00728920, thiscall), and +0xEC becomes 1.
// Then the live counter 0x0092617C drops, the list node at +0xE4 gets vtable
// 0x00890970 and is removed from its list (0x005D5A50, `ret 0x4`), and the
// base destructor 0x0067B970 runs. Thiscall, bare `ret`.
using Find67be90Fn = void*(void* key);
using Remove67be90Fn = void NFS_THISCALL(void* list, void* node);

void NFS_THISCALL Destroy_67be90(void* self) {
    auto* const obj = static_cast<Class_008A9E7C*>(self);
    unsigned char* const node = static_cast<unsigned char*>(self) + 0xe4;
    obj->field_0 = NFS_AT(sceneryPhysicsPrimaryDispatch);
    obj->field_8 = NFS_AT(sceneryPhysicsMember08Dispatch);
    obj->field_2c = NFS_AT(sceneryPhysicsMember2CDispatch);
    obj->field_34 = NFS_AT(sceneryPhysicsMember34Dispatch);
    obj->field_40 = NFS_AT(rdata_008A9CB8, 0x114);
    obj->field_94 = NFS_AT(rdata_008A9CB8, 0xf8);
    obj->field_9c = NFS_AT(rdata_008A9CB8, 0xf0);
    At<unsigned>(node, 0) = NFS_AT(rdata_008A9CB8, 0xd8);
    if (void* const holder = obj->field_f0) {
        At<unsigned>(holder, 0x38) = 0;
        void* const again = obj->field_f0;
        if (again != nullptr && obj->field_ec != 1) {
            void* const resource = ::nfs::CodeAt<Find67be90Fn>(0x00723c90u)(
                At<void*>(again, 0x2c));
            if (resource != nullptr) {
                At<unsigned char>(resource, 4) &= 0xef;
                ::nfs::Named<::nfs::world::Notify_728920Fn>(&::nfs::world::Notify_728920)(resource);
            }
            obj->field_ec = 1;
        }
    }
    --NFS_OBJ(bss_0092617C);
    At<unsigned>(node, 0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Remove67be90Fn>(0x005d5a50u)(At<void*>(node, 4), node);
    static_cast<PhysicsModel*>(self)->Destroy();
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

}  // namespace

// 0x0067BF80, 177 bytes. Publishes a snapshot of a slot table: the record
// for id (short +0x08) comes from the table at 0x009261C0 (0x0067B890,
// `ret 0x4`), gets the sim time (0x006E8DE0) in its first word, and for
// every entry i below short +0x0C (re-read each step; entries are 0x40
// bytes from +0x3C) the bit i of the mask at record +0x08 is cleared when
// the entry's resource (0x00723C90) exists with flag 0x10 clear in byte
// +0x04, and set otherwise; indices from 0x800 up leave the mask alone.
// Each entry's object at +0x48 is then destroyed through slot +0x00 with 1
// and cleared. Thiscall, bare `ret`.
using Record67bf80Fn = void* NFS_THISCALL(void* table, int id);
using Time67bf80Fn = float();
using Find67bf80Fn = void*(void* key);
using Delete67bf80Fn = void NFS_THISCALL(void* self, unsigned flags);

void NFS_THISCALL Publish_67bf80(void* self) {
    unsigned char* const record = static_cast<unsigned char*>(
        ::nfs::CodeAt<Record67bf80Fn>(0x0067b890u)(
            reinterpret_cast<void*>(NFS_AT(bss_009261C0)), At<short>(self, 0x08)));
    At<float>(record, 0) = ::nfs::sim::SimulationClock::ElapsedSeconds();
    unsigned char* entry = static_cast<unsigned char*>(self) + 0x48;
    for (unsigned i = 0; static_cast<int>(i) < At<short>(self, 0x0c);
         ++i, entry += 0x40) {
        if (i < 0x800) {
            void* const resource = ::nfs::CodeAt<Find67bf80Fn>(0x00723c90u)(
                At<void*>(entry, static_cast<unsigned>(-0xc)));
            unsigned& word = At<unsigned>(record, 8 + (i >> 5) * 4);
            const unsigned bit = 1u << (i & 0x1f);
            if (resource != nullptr &&
                (At<unsigned char>(resource, 4) & 0x10) == 0) {
                word &= ~bit;
            } else {
                word |= bit;
            }
        }
        if (void* const object = At<void*>(entry, 0)) {
            Slot<Delete67bf80Fn>(object, 0)(object, 1);
            At<void*>(entry, 0) = nullptr;
        }
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00672aa0, nfs::car::Detach_672aa0);
NFS_DIAGNOSTIC_CODE(0x00672aa0, nfs::car::Detach_672aa0);
NFS_BIND_CODE(0x00672ae0, nfs::car::Release_672ae0);
NFS_DIAGNOSTIC_CODE(0x00672ae0, nfs::car::Release_672ae0);
NFS_BIND_CODE(0x006737b0, nfs::car::Sample_6737b0);
NFS_DIAGNOSTIC_CODE(0x006737b0, nfs::car::Sample_6737b0);
NFS_BIND_CODE(0x006764f0, nfs::car::Append_6764f0);
NFS_DIAGNOSTIC_CODE(0x006764f0, nfs::car::Append_6764f0);
NFS_BIND_CODE(0x00676a60, nfs::car::Sort3_676a60);
NFS_DIAGNOSTIC_CODE(0x00676a60, nfs::car::Sort3_676a60);
NFS_BIND_CODE(0x00676bf0, nfs::car::PopHeap_676bf0);
NFS_DIAGNOSTIC_CODE(0x00676bf0, nfs::car::PopHeap_676bf0);
NFS_BIND_CODE(0x006778b0, nfs::car::Refresh_6778b0);
NFS_DIAGNOSTIC_CODE(0x006778b0, nfs::car::Refresh_6778b0);
NFS_BIND_CODE(0x006798a0, nfs::car::Construct_6798a0);
NFS_DIAGNOSTIC_CODE(0x006798a0, nfs::car::Construct_6798a0);
NFS_BIND_CODE(0x0067aca0, nfs::car::Remove_67aca0);
NFS_DIAGNOSTIC_CODE(0x0067aca0, nfs::car::Remove_67aca0);
NFS_BIND_CODE(0x0067b1c0, nfs::car::PopHeap_67b1c0);
NFS_DIAGNOSTIC_CODE(0x0067b1c0, nfs::car::PopHeap_67b1c0);
NFS_BIND_CODE(0x0067b3c0, nfs::car::Notify_67b3c0);
NFS_DIAGNOSTIC_CODE(0x0067b3c0, nfs::car::Notify_67b3c0);
NFS_BIND_CODE(0x0067b4b0, nfs::car::Match_67b4b0);
NFS_DIAGNOSTIC_CODE(0x0067b4b0, nfs::car::Match_67b4b0);
NFS_BIND_CODE(0x0067b4f0, nfs::car::Detach_67b4f0);
NFS_DIAGNOSTIC_CODE(0x0067b4f0, nfs::car::Detach_67b4f0);
NFS_BIND_CODE(0x0067bda0, nfs::car::IsReady_67bda0);
NFS_DIAGNOSTIC_CODE(0x0067bda0, nfs::car::IsReady_67bda0);
NFS_BIND_CODE(0x0067be90, nfs::car::Destroy_67be90);
NFS_DIAGNOSTIC_CODE(0x0067be90, nfs::car::Destroy_67be90);
NFS_BIND_CODE(0x0067bf80, nfs::car::Publish_67bf80);
NFS_DIAGNOSTIC_CODE(0x0067bf80, nfs::car::Publish_67bf80);
