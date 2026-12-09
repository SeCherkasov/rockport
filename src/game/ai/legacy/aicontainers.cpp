#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/object_index_storage.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/ai/racing/race_potential_roster.h"
#include "game/containers/record_sequence32.h"
#include "game/memory/runtime_memory.h"
#include "game/containers/ordered_tree_navigation.h"
#include <bit>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/legacy/class_008921c4.h"
#include "game/ai/legacy/class_00892d20.h"
#include "game/sim/registered_interface.h"
#include "game/race/racers/gracerinfo.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::ai {
void NFS_THISCALL Aquire_423860(void* self, void* vehicle);
}  // namespace nfs::ai
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl



// Accumulate, Add, Advance, Allocate and others, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00401F10, 33 bytes. Constructor of a list entry: the vtable 0x00890970,
// the owner at +0x4, and self added to the owner's list under the key
// (UTL::COM::Object::_IList::Add, 0x005D7930, thiscall on the owner,
// `ret 0x8`); answers self. thiscall, `ret 0x8`.
using Add401f10Fn = void* NFS_THISCALL(void* self, unsigned key,
                                       const void* value);

void* NFS_THISCALL Construct_401f10(void* self, void* owner, unsigned key) {
    auto* const obj = static_cast<::nfs::sim::RegisteredInterface*>(self);
    obj->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    obj->registry = owner;
    ::nfs::Named<Add401f10Fn>(&::nfs::stl::SortedInsert8)(owner, key, self);
    return self;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004083E0, 57 bytes. Deletes the object at +0xB8 through its slot 0
// with 1 and clears the field, then copies the word at 0x0091DDBC into
// +0xC4 (both paths). Thiscall, bare `ret`.
using Delete4083e0Fn = void NFS_THISCALL(void* self, int flags);

void NFS_THISCALL Reset_4083e0(void* self) {
    void* const owned = At<void*>(self, 0xb8);
    if (owned != nullptr) {
        Slot<Delete4083e0Fn>(owned, 0x0)(owned, 1);
        At<void*>(self, 0xb8) = nullptr;
    }
    At<unsigned>(self, 0xc4) = NFS_OBJ(sharedNullGameKey);
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
// Routes a float through st(0), as the original's `fld`/`fstp` pair does:
// a signalling NaN comes out quiet, which a plain word copy would not do.
inline float ThroughX87(float value) {
    long double wide = value;
    asm("" : "+t"(wide));
    return static_cast<float>(wide);
}

}  // namespace

// 0x00409740, 23 bytes. Stores the pair into entry `index` (eight bytes
// each) of the table at +0x24, each float through the coprocessor.
// Thiscall, three stack words, `ret 0xc`.
void NFS_THISCALL SetPair_409740(void* self, int index, float first,
                                 float second) {
    At<float>(self, 0x24 + index * 8) = ThroughX87(first);
    At<float>(self, 0x28 + index * 8) = ThroughX87(second);
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0040C640, 22 bytes. 1 when the signed short at `first` is below the one
// at `second`, else 0 (all of eax). Stdcall, two words, `ret 0x8`.
int NFS_STDCALL Less_40c640(const short* first, const short* second) {
    return *first < *second ? 1 : 0;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {// 0x005D29D0, FastMem_Alloc: thiscall, two stack words, `ret 0x8`.

}  // namespace

// 0x0040C760, 26 bytes. Allocates `count` 0x20-byte records from gFastMem
// (0x00925B30, FastMem_Alloc 0x005D29D0) under the name at 0x00890F10.
// Stdcall, one word, `ret 0x4`.
void* NFS_STDCALL Allocate_40c760(unsigned count) {
    return ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, count << 5,
        reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x005D0370, FastMem::Free: thiscall (block, size, tag), `ret 0xc`.

// 0x0040CDB0, 32 bytes. Returns a block to gFastMem (0x00925B30) with the
// tag "STL" (0x00890F10); a null block is left alone. Stdcall, `ret 0x8`.
void NFS_STDCALL Free_40cdb0(void* block, unsigned size) {
    if (block == nullptr) {
        return;
    }
    ::nfs::memory::FastMemFree(
        ::nfs::memory::kFastMem, block, size,
        reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0040D660, 18 bytes. Advances the cursor at +0x0 by `count` records of
// 0x20 bytes; answers `this`. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Advance_40d660(void* self, int count) {
    At<unsigned>(self, 0x0) += static_cast<unsigned>(count) << 5;
    return self;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0040D810, 18 bytes. As 0x0040D660 with 0x1C-byte records.
void* NFS_THISCALL Advance_40d810(void* self, int count) {
    At<unsigned>(self, 0x0) += static_cast<unsigned>(count) * 0x1cu;
    return self;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0040DA40, 18 bytes. The same body as 0x0040D660.
void* NFS_THISCALL Advance_40da40(void* self, int count) {
    At<unsigned>(self, 0x0) += static_cast<unsigned>(count) << 5;
    return self;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {// 0x005D29D0, FastMem_Alloc: thiscall, two stack words, `ret 0x8`.

}  // namespace

// 0x0040DCD0, 23 bytes. Allocates `size` bytes from gFastMem (0x00925B30,
// FastMem_Alloc 0x005D29D0) under the name at 0x00890F10. Stdcall, one
// word, `ret 0x4`.
void* NFS_STDCALL Allocate_40dcd0(unsigned size) {
    return ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, size,
        reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0040ED30, 17 bytes. Ring slot `back` steps behind the head at +0x4C,
// wrapped to sixteen: self + 4 + 4 * ((head - back) & 15). Thiscall, one
// stack word, `ret 0x4`.
void* NFS_THISCALL Entry_40ed30(void* self, int back) {
    const unsigned index =
        static_cast<unsigned>(At<int>(self, 0x4c) - back) & 0xfu;
    return static_cast<unsigned char*>(self) + 4 + index * 4;
}

}  // namespace nfs::ai

namespace nfs::ai {
// A float word whose bits travel untouched unless arithmetic is done on
// it: the original copies its accumulators with `mov`, not `fld`/`fstp`.
union Word41dbe0 {
    float value;
    unsigned bits;
};

// 0x00410290, 40 bytes. COM entry destructor: vtable back to 0x00890970,
// leave the owner's list at +0x04 (0x005D5A50, thiscall on the list), and
// with bit 0 of `flags` free the block (0x00652B00, cdecl). Answers self.
// Thiscall, `ret 0x4`.
using Remove410290Fn = void NFS_THISCALL(void* list, void* entry);
using Free410290Fn = void* (void* block);

void* NFS_THISCALL Destroy_410290(void* self, unsigned flags) {
    void* const list = At<void*>(self, 0x4);
    At<unsigned>(self, 0x0) = ::nfs::shared::BaseInterfaceTableAddress();
    ::nfs::CodeAt<Remove410290Fn>(0x005d5a50u)(list, self);
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00416340, 58 bytes. When the object's list (+0x04 of `object`) holds
// the interface for key 0x004037E0 (0x005D59F0) and its slot +0x50 gives
// a record, adds the record's +0x18 into the float at +0x00 and 1.0f
// (0x0089096C) into the float at +0x04. Thiscall, `ret 0x4`.
using Find416340Fn = void* NFS_THISCALL(void* list, unsigned key);
using Get416340Fn = void* NFS_THISCALL(void* self);

void NFS_THISCALL Accumulate_416340(void* self, void* object) {
    void* const found = ::nfs::Named<Find416340Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x004037e0u));
    if (found == nullptr) {
        return;
    }
    void* const record = Slot<Get416340Fn>(found, 0x50)(found);
    if (record == nullptr) {
        return;
    }
    At<float>(self, 0x0) = At<float>(record, 0x18) + At<float>(self, 0x0);
    At<float>(self, 0x4) = At<float>(self, 0x4) + NFS_OBJ(sharedUnitAndBaseInterface, .unity);
}

}  // namespace nfs::ai


namespace nfs::ai {
// 0x00418E20, 99 bytes. Vtable 0x00892D00 slot 10: passes the argument
// to the own slot +0x4 and to the child at +0x4 (slot +0x1C) when there
// is one. When the child is the "AIActionHeliExit" action (its +0x38
// equals stringhash32 of 0x0089110C) and its slot +0xC agrees, the
// owner's list at [+0x14]+0x4 is searched for key 0x00403700
// (0x005D59F0, thiscall `ret 0x4`) and the found entry gets slot +0x8C.
// Thiscall, `ret 0x4`.
using Heli418e20ArgFn = void NFS_THISCALL(void* self, void* arg);
using Heli418e20HashFn = unsigned(const char* text);
using Heli418e20BoolFn = bool NFS_THISCALL(void* self);
using Heli418e20FindFn = void* NFS_THISCALL(void* list, unsigned key);
using Heli418e20PlainFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Forward_418e20(void* self, void* arg) {
    auto* const obj = static_cast<Class_00892D20*>(self);
    Slot<Heli418e20ArgFn>(self, 0x4)(self, arg);
    void* const child = obj->field_4;
    if (child != nullptr) {
        Slot<Heli418e20ArgFn>(child, 0x1c)(child, arg);
    }
    const unsigned hash = ::nfs::Named<Heli418e20HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(helicopterExitActionName)));
    void* const action = obj->field_4;
    if (action == nullptr || hash != At<unsigned>(action, 0x38)) {
        return;
    }
    if (!Slot<Heli418e20BoolFn>(action, 0xc)(action)) {
        return;
    }
    void* const owner = obj->field_14;
    void* const found = ::nfs::Named<Heli418e20FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(owner, 0x4), CodeAddress(0x00403700u));
    Slot<Heli418e20PlainFn>(found, 0x8c)(found);
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
unsigned char* Bytes_406e20(void* base) {
    return static_cast<unsigned char*>(base);
}

}  // namespace

// 0x00419DA0, 49 bytes. Passes `vehicle` to the part at this-0x1C (slot
// +0x08, its byte is the answer), then, when the vehicle's list (+0x04)
// holds the interface for key 0x004038E0 (0x005D59F0), calls that
// interface's slot +0x08. Thiscall, `ret 0x4`.
using Add419da0Fn = bool NFS_THISCALL(void* self, void* vehicle);
using Find419da0Fn = void* NFS_THISCALL(void* list, unsigned key);
using Plain419da0Fn = void NFS_THISCALL(void* self);

bool NFS_THISCALL Add_419da0(void* self, void* vehicle) {
    void* const part = Bytes_406e20(self) - 0x1c;
    const bool added = Slot<Add419da0Fn>(part, 0x8)(part, vehicle);
    void* const found = ::nfs::Named<Find419da0Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(vehicle, 0x4), CodeAddress(0x004038e0u));
    if (found != nullptr) {
        Slot<Plain419da0Fn>(found, 0x8)(found);
    }
    return added;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0041BFB0, 20 bytes. Stores at `*out` the cursor at +0x0 advanced by
// `count` 0x1C-byte records; answers `out`. Thiscall, two stack words,
// `ret 0x8`.
unsigned* NFS_THISCALL Offset_41bfb0(void* self, unsigned* out, int count) {
    *out = static_cast<unsigned>(count * 0x1c) + At<unsigned>(self, 0x0);
    return out;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {

}  // namespace

// 0x0041CAB0, 65 bytes. Frees a tree branch: for each node down the
// left links (+0x00) until one whose byte +0x0F is set, the right subtree
// (+0x08) is freed recursively (by address, 0x0041CAB0) and the 16-byte
// node returned to gFastMem (0x005D0370, thiscall, `ret 0xc`). Thiscall,
// `ret 0x4`.
using Erase41cab0Fn = void NFS_THISCALL(void* tree, void* node);

void NFS_THISCALL Erase_41cab0(void* self, void* node) {
    while (At<unsigned char>(node, 0xf) == 0) {
        ::nfs::Named<Erase41cab0Fn>(&::nfs::ai::Erase_41cab0)(self, At<void*>(node, 0x8));
        void* const next = At<void*>(node, 0x0);
        if (node != nullptr) {
            ::nfs::memory::FastMemFree(
                ::nfs::memory::kFastMem, node, 0x10u, nullptr);
        }
        node = next;
    }
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0041DBE0, 98 bytes. std::for_each with a two-float functor by value,
// returned through the hidden pointer (cdecl, `ret`, eax = out). For
// every element of [first, last) the element's list at +0x4 is searched
// for key 0x004037E0 (0x005D59F0, thiscall `ret 0x4`); when found and
// its slot +0x50 hands out a record, the record's +0x18 is added to the
// first word and 1.0f (0x0089096C) to the second, each rounded back into
// its argument slot (`fstp` at 0x0041DC15 and 0x0041DC23). Then both
// words are copied out with `mov`.
using Sum41dbe0FindFn = void* NFS_THISCALL(void* list, unsigned key);
using Sum41dbe0GetFn = void* NFS_THISCALL(void* self);

unsigned* Accumulate_41dbe0(unsigned* out, void** first, void** last,
                            unsigned total, unsigned count) {
    volatile Word41dbe0 sum;
    volatile Word41dbe0 number;
    sum.bits = total;
    number.bits = count;
    for (void** at = first; at != last; ++at) {
        void* const found = ::nfs::Named<Sum41dbe0FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(*at, 0x4), CodeAddress(0x004037e0u));
        if (found == nullptr) {
            continue;
        }
        void* const record = Slot<Sum41dbe0GetFn>(found, 0x50)(found);
        if (record == nullptr) {
            continue;
        }
        sum.value = sum.value + At<float>(record, 0x18);
        number.value = number.value + NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    out[0] = sum.bits;
    out[1] = number.bits;
    return out;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0041E5B0, 20 bytes. As 0x0041BFB0 moving back by 0x20-byte records.
unsigned* NFS_THISCALL Offset_41e5b0(void* self, unsigned* out, int count) {
    *out = At<unsigned>(self, 0x0) - (static_cast<unsigned>(count) << 5);
    return out;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0041EBA0, 42 bytes. Keyed lookup of the word at +0x00 in the sorted
// table at 0x0092FEB4 (count at 0x0092FEBC, 8-byte records) through
// 0x005D51F0 (cdecl); answers the record's second word or 0. A zero key
// answers 0 at once. Thiscall, bare `ret`.
using Search41eba0Fn = void*(const void* first, const void* last,
                             unsigned key);

unsigned NFS_THISCALL Lookup_41eba0(void* self) {
    return reinterpret_cast<unsigned>(static_cast<race::RacerInfo*>(self)->ResolveVehicle());
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00423950, 50 bytes. Acquires `other`'s target: ignored when it is
// this, null, or its byte +0x2C is clear; with a vehicle at +0x1C that
// goes to 0x00423860, else the position at +0x10 goes to 0x004238B0 (both
// thiscall, `ret 0x4`, reached by tail `jmp`). Thiscall, `ret 0x4`.
using Aquire423950Fn = void NFS_THISCALL(void* self, void* what);

void NFS_THISCALL Aquire_423950(void* self, void* other) {
    if (other == self || other == nullptr ||
        At<unsigned char>(other, 0x2c) == 0) {
        return;
    }
    void* const vehicle = At<void*>(other, 0x1c);
    if (vehicle != nullptr) {
        ::nfs::Named<Aquire423950Fn>(&::nfs::ai::Aquire_423860)(self, vehicle);
        return;
    }
    ::nfs::CodeAt<Aquire423950Fn>(0x004238b0u)(self,
                                               Bytes_406e20(other) + 0x10);
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00424840, 33 bytes. vtable 0x0089157C slot 7: the allocator's
// allocation of `count` words from gFastMem (FastMem_Alloc, 0x005D29D0,
// thiscall on 0x00925B30, `ret 0x8`: count * 4, the tag 0x008915AC),
// reached by a tail jump over the rewritten arguments; the second argument
// is overwritten unread. thiscall, `ret 0x8`.

void* NFS_THISCALL Allocate_424840(void* self, unsigned count,
                                   unsigned unused) {
    static_cast<void>(self);
    static_cast<void>(unused);
    return ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, count * 4u,
        reinterpret_cast<const char*>(NFS_AT(rdata_008915AC)));
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00424870, 35 bytes. vtable 0x0089157C slot 8: the allocator's free of
// `count` words back to gFastMem (FastMem_Free, 0x005D0370, thiscall on
// 0x00925B30, `ret 0xc`: block, count * 4, the tag 0x008915AC). ecx is not
// read. thiscall, `ret 0x8`.

void NFS_THISCALL Free_424870(void* self, void* block, unsigned count) {
    static_cast<void>(self);
    ::nfs::memory::FastMemFree(
        ::nfs::memory::kFastMem, block, count * 4u,
        reinterpret_cast<const char*>(NFS_AT(rdata_008915AC)));
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
unsigned char* Bytes_407790(void* base) {
    return static_cast<unsigned char*>(base);
}

}  // namespace

// 0x00424B20, 63 bytes. Builds a pair of spans around `centre` with
// half-width `half`: the lower span at +0x00 from centre-half and the
// upper at +0x18 from centre+half (0x0041C1D0, thiscall, `ret 0xc`, both
// given this and `source`), then `tag` goes to +0x30. Answers this.
// Thiscall, `ret 0x10`.
using Span424b20Fn = void NFS_THISCALL(void* span, void* owner,
                                       void* source, float at);

void* NFS_THISCALL Construct_424b20(void* self, unsigned tag, void* source,
                                    float centre, float half) {
    ::nfs::CodeAt<Span424b20Fn>(0x0041c1d0u)(self, self, source,
                                             centre - half);
    ::nfs::CodeAt<Span424b20Fn>(0x0041c1d0u)(Bytes_407790(self) + 0x18,
                                             self, source, centre + half);
    At<unsigned>(self, 0x30) = tag;
    return self;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x004254C0, 76 bytes. Fills `answer` from entry `index` of the
// 0x60-byte table at 0x0092CD18: its word array (+0x04, count +0x0C) and
// the four words passed by value go to 0x0041DA00 (cdecl, seven words).
// Answers `answer`. Cdecl, bare `ret`.
void* Fold_4254c0(void* answer, int index, unsigned a, unsigned b,
                  unsigned c, unsigned d) {
    unsigned char* const entry =
        ::nfs::OpaqueAt(::nfs::sim::ObjectIndexStorage::Address()) + static_cast<unsigned>(index) * 0x60u;
    void** const first = At<void**>(entry, 0x4);
    const unsigned count = At<unsigned>(entry, 0xc);
    RacePotentialRoster::MaximumExtents(answer, first, first + count,
        a, b, c, d);
    return answer;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00425510, 69 bytes. Fills `answer` from entry `index` of the
// 0x60-byte table at 0x0092CD18: its word array (+0x04, count +0x0C) and
// the three words passed by value go to 0x0041DAD0 (cdecl, six words,
// answers its first). Answers `answer`. Cdecl, bare `ret`.
void* Fold_425510(void* answer, int index, unsigned a, unsigned b,
                  unsigned c) {
    unsigned char* const entry =
        ::nfs::OpaqueAt(::nfs::sim::ObjectIndexStorage::Address()) + static_cast<unsigned>(index) * 0x60u;
    void** const first = At<void**>(entry, 0x4);
    const unsigned count = At<unsigned>(entry, 0xc);
    RacePotentialRoster::MinimumGrip(answer, first, first + count,
        a, b, c);
    return answer;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00425560, 49 bytes. Fills `answer` from entry `index` of the
// 0x60-byte table at 0x0092CD18: its word array (+0x04, count +0x0C) and
// `value` go to 0x0041DB60 (cdecl, four words, answers its first).
// Answers `answer`. Cdecl, bare `ret`.
void* Fold_425560(void* answer, int index, unsigned value) {
    unsigned char* const entry =
        ::nfs::OpaqueAt(::nfs::sim::ObjectIndexStorage::Address()) + static_cast<unsigned>(index) * 0x60u;
    void** const first = At<void**>(entry, 0x4);
    const unsigned count = At<unsigned>(entry, 0xc);
    RacePotentialRoster::MinimumSpeed(answer, first, first + count,
        value);
    return answer;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {// 0x0041C690, tree iterator increment: thiscall, bare `ret`.

}  // namespace

// 0x0042D360, 18 bytes. Post-increment of a tree iterator: stores the old
// node at `*out`, steps (0x0041C690) and answers `out`. The second word is
// the unused `int` of `operator++(int)`. Thiscall, two stack words,
// `ret 0x8`.
void** NFS_THISCALL PostIncrement_42d360(void** self, void** out,
                                         int /*unused*/) {
    void* const node = *self;
    reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(self)->Next();
    *out = node;
    return out;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00432AB0, 82 bytes. Every object of the pointer vector +0x1C..+0x20
// gets its slot +0xC (thiscall, no stack words); the end is re-read each
// step. The storage then goes back to gFastMem (FastMem_Free 0x005D0370,
// thiscall, `ret 0xc`) with its capacity in bytes (+0x24), the three
// pointers are cleared and so is the halfword +0x32. Thiscall, `ret`.
using Reset432ab0EachFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Reset_432ab0(void* self) {
    // `self` is the part at +0x48 of the ::nfs::ai::Class_008921C4.
    auto* const object_obj = reinterpret_cast<::nfs::ai::Class_008921C4*>(
        static_cast<unsigned char*>(self) - 0x48);
    for (void** at = At<void**>(self, 0x1c); at != At<void**>(self, 0x20);
         ++at) {
        void* const object = *at;
        Slot<Reset432ab0EachFn>(object, 0xc)(object);
    }
    void** const first = At<void**>(self, 0x1c);
    if (first != nullptr) {
        const unsigned count = static_cast<unsigned>(
            (reinterpret_cast<unsigned char*>(At<void**>(self, 0x24)) -
             reinterpret_cast<unsigned char*>(first)) >> 2);
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, first, count << 2, nullptr);
    }
    At<void*>(self, 0x1c) = nullptr;
    At<void*>(self, 0x20) = nullptr;
    At<void*>(self, 0x24) = nullptr;
    object_obj->field_7a = 0;
}

}  // namespace nfs::ai

namespace nfs::ai {
struct Record43d9d0 {
    unsigned words[8];
};
static_assert(sizeof(Record43d9d0) == 0x20);

// 0x0043D9D0, 84 bytes. Builds a 32-byte record on the stack from the
// three words at the first argument (E+4), the three at the fourth
// (E+0x10), then the second (E+8) and third (E+0xC) words, and pushes it
// onto the vector at +0x10 (0x004393F0, thiscall, `ret 0x4`, by
// pointer). Thiscall, `ret 0x10`.

void NFS_THISCALL PushRecord_43d9d0(void* self, const unsigned* first,
                                    unsigned second, unsigned third,
                                    const unsigned* fourth) {
    Record43d9d0 record;
    record.words[0] = first[0];
    record.words[1] = first[1];
    record.words[2] = first[2];
    record.words[3] = fourth[0];
    record.words[4] = fourth[1];
    record.words[5] = fourth[2];
    record.words[6] = second;
    record.words[7] = third;
    reinterpret_cast<containers::RecordSequence32*>(
        static_cast<unsigned char*>(self) + 0x10)->Append(&record);
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
unsigned char* Bytes_403010(void* base) {
    return static_cast<unsigned char*>(base);
}

}  // namespace

// 0x0043DC30, 45 bytes. When the object's list (+0x04 of `object`) holds
// an interface for key 0x004040E0 (0x005D59F0, thiscall on the list), the
// found pointer is appended to the vector at +0x18 (0x004391D0, thiscall,
// takes the address of the slot). Thiscall, `ret 0x4`.
using Find43dc30Fn = void* NFS_THISCALL(void* list, unsigned key);
using Push43dc30Fn = void NFS_THISCALL(void* vector, void* const* item);

void NFS_THISCALL Attach_43dc30(void* self, void* object) {
    void* found = ::nfs::Named<Find43dc30Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x004040e0u));
    if (found != nullptr) {
        ::nfs::CodeAt<Push43dc30Fn>(0x004391d0u)(Bytes_403010(self) + 0x18,
                                                 &found);
    }
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00401f10, nfs::ai::Construct_401f10);
NFS_DIAGNOSTIC_CODE(0x00401f10, nfs::ai::Construct_401f10);
NFS_BIND_CODE(0x004083e0, nfs::ai::Reset_4083e0);
NFS_DIAGNOSTIC_CODE(0x004083e0, nfs::ai::Reset_4083e0);
NFS_BIND_CODE(0x00409740, nfs::ai::SetPair_409740);
NFS_DIAGNOSTIC_CODE(0x00409740, nfs::ai::SetPair_409740);
NFS_BIND_CODE(0x0040c640, nfs::ai::Less_40c640);
NFS_DIAGNOSTIC_CODE(0x0040c640, nfs::ai::Less_40c640);
NFS_BIND_CODE(0x0040c760, nfs::ai::Allocate_40c760);
NFS_DIAGNOSTIC_CODE(0x0040c760, nfs::ai::Allocate_40c760);
NFS_BIND_CODE(0x0040cdb0, nfs::ai::Free_40cdb0);
NFS_DIAGNOSTIC_CODE(0x0040cdb0, nfs::ai::Free_40cdb0);
NFS_BIND_CODE(0x0040d660, nfs::ai::Advance_40d660);
NFS_DIAGNOSTIC_CODE(0x0040d660, nfs::ai::Advance_40d660);
NFS_BIND_CODE(0x0040d810, nfs::ai::Advance_40d810);
NFS_DIAGNOSTIC_CODE(0x0040d810, nfs::ai::Advance_40d810);
NFS_BIND_CODE(0x0040da40, nfs::ai::Advance_40da40);
NFS_DIAGNOSTIC_CODE(0x0040da40, nfs::ai::Advance_40da40);
NFS_BIND_CODE(0x0040dcd0, nfs::ai::Allocate_40dcd0);
NFS_DIAGNOSTIC_CODE(0x0040dcd0, nfs::ai::Allocate_40dcd0);
NFS_BIND_CODE(0x0040ed30, nfs::ai::Entry_40ed30);
NFS_DIAGNOSTIC_CODE(0x0040ed30, nfs::ai::Entry_40ed30);
NFS_BIND_CODE(0x00410290, nfs::ai::Destroy_410290);
NFS_DIAGNOSTIC_CODE(0x00410290, nfs::ai::Destroy_410290);
NFS_BIND_CODE(0x00416340, nfs::ai::Accumulate_416340);
NFS_DIAGNOSTIC_CODE(0x00416340, nfs::ai::Accumulate_416340);
NFS_BIND_CODE(0x00418e20, nfs::ai::Forward_418e20);
NFS_DIAGNOSTIC_CODE(0x00418e20, nfs::ai::Forward_418e20);
NFS_BIND_CODE(0x00419da0, nfs::ai::Add_419da0);
NFS_DIAGNOSTIC_CODE(0x00419da0, nfs::ai::Add_419da0);
NFS_BIND_CODE(0x0041bfb0, nfs::ai::Offset_41bfb0);
NFS_DIAGNOSTIC_CODE(0x0041bfb0, nfs::ai::Offset_41bfb0);
NFS_BIND_CODE(0x0041cab0, nfs::ai::Erase_41cab0);
NFS_DIAGNOSTIC_CODE(0x0041cab0, nfs::ai::Erase_41cab0);
NFS_BIND_CODE(0x0041dbe0, nfs::ai::Accumulate_41dbe0);
NFS_DIAGNOSTIC_CODE(0x0041dbe0, nfs::ai::Accumulate_41dbe0);
NFS_BIND_CODE(0x0041e5b0, nfs::ai::Offset_41e5b0);
NFS_DIAGNOSTIC_CODE(0x0041e5b0, nfs::ai::Offset_41e5b0);
NFS_BIND_CODE(0x0041eba0, nfs::ai::Lookup_41eba0);
NFS_DIAGNOSTIC_CODE(0x0041eba0, nfs::ai::Lookup_41eba0);
NFS_BIND_CODE(0x00423950, nfs::ai::Aquire_423950);
NFS_DIAGNOSTIC_CODE(0x00423950, nfs::ai::Aquire_423950);
NFS_BIND_CODE(0x00424840, nfs::ai::Allocate_424840);
NFS_DIAGNOSTIC_CODE(0x00424840, nfs::ai::Allocate_424840);
NFS_BIND_CODE(0x00424870, nfs::ai::Free_424870);
NFS_DIAGNOSTIC_CODE(0x00424870, nfs::ai::Free_424870);
NFS_BIND_CODE(0x00424b20, nfs::ai::Construct_424b20);
NFS_DIAGNOSTIC_CODE(0x00424b20, nfs::ai::Construct_424b20);
NFS_BIND_CODE(0x004254c0, nfs::ai::Fold_4254c0);
NFS_DIAGNOSTIC_CODE(0x004254c0, nfs::ai::Fold_4254c0);
NFS_BIND_CODE(0x00425510, nfs::ai::Fold_425510);
NFS_DIAGNOSTIC_CODE(0x00425510, nfs::ai::Fold_425510);
NFS_BIND_CODE(0x00425560, nfs::ai::Fold_425560);
NFS_DIAGNOSTIC_CODE(0x00425560, nfs::ai::Fold_425560);
NFS_BIND_CODE(0x0042d360, nfs::ai::PostIncrement_42d360);
NFS_DIAGNOSTIC_CODE(0x0042d360, nfs::ai::PostIncrement_42d360);
NFS_BIND_CODE(0x00432ab0, nfs::ai::Reset_432ab0);
NFS_DIAGNOSTIC_CODE(0x00432ab0, nfs::ai::Reset_432ab0);
NFS_BIND_CODE(0x0043d9d0, nfs::ai::PushRecord_43d9d0);
NFS_DIAGNOSTIC_CODE(0x0043d9d0, nfs::ai::PushRecord_43d9d0);
NFS_BIND_CODE(0x0043dc30, nfs::ai::Attach_43dc30);
NFS_DIAGNOSTIC_CODE(0x0043dc30, nfs::ai::Attach_43dc30);
