#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/containers/record_sequence32.h"
#include "game/ai/original_data/low_rdata.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/legacy/goalfactory.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/formations/rollingblockformation.h"
#include "game/stl/algorithms/fillrecords.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstring>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void* NFS_THISCALL Construct_43f120(void* self);
}  // namespace nfs::attrib
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// 0x0043F520, 502 bytes, thiscall, `ret 0x8` -- `this` in ecx (`mov ebx,ecx`
// at 0x0043F53B) and two stack words. Only the second is read: [esp+0x60] at
// 0x0043F547 with esp at E-0x58 is [esp_entry+8], and no instruction touches
// [esp_entry+4]. The answer is `this` (`mov eax,ebx` at 0x0043F706), which is
// what a constructor leaves.
//
// The body is the constructor of the goal the string at 0x00892F00 names,
// `AIGoalRam`: 0x0043F120 builds the base, the vtable at 0x00892F34 goes in,
// two attributes set the two shaping numbers, and five approach records are
// appended to the vector at this+0x10.
//
// Neither of the two attribute keys has a name -- `nfsre names 0xC146FC03` and
// `0x5C9F5F55` both answer nothing -- so they stay as numbers. Nor does the map
// key 0x004037E0, which is a key and not an address: 0x005D59F0 is
// nfs::stl::SortedFindValue8, thiscall over one word, and the word it is given
// is what it compares against the keys of an eight-byte-pair vector.
//
// Getting to the attribute owner (0x0043F551 through 0x0043F591):
//
//   the second argument's slot +0x08 is called on itself, its answer's +0x1C is
//   taken, that object's +0x04 is the pair vector the key above is looked up
//   in, and the found object's slot +0x10 answers the owner. Three tests stand
//   on that path -- 0x0043F561, 0x0043F579 and 0x0043F586 -- and all three land
//   on the same place, 0x0043F5CC, where the two numbers are the constants
//   0x3F000000 (0.5f) and 0x40000000 (2.0f) instead.
//
// Both numbers are stored as words and read back as floats -- `mov [ebx+0x20],
// eax` at 0x0043F5AF against `fld DWORD PTR [ebx+0x20]` at 0x0043F5DA and
// 0x0043F5FA -- so they go through ::nfs::StoreWord. +0x24 is written the same
// way and only read elsewhere; it is written the same way here for the same
// reason.
//
// The two shaped numbers are each an `fstp` to a four-byte slot, so both are
// real narrowings and both get a slot of their own:
//
//   0x0043F5DA..0x0043F5F6   1.0f (ds:0x0089096C) - value * 0.8f (ds:0x0089119C)
//   0x0043F5FA..0x0043F609   2.0f (ds:0x00890D3C) - value * 5.0f (ds:0x00890DA4)
//
// The first is kept in the second argument's own stack slot -- [esp+0x60] is
// written at 0x0043F5F6 and read back at 0x0043F610 and 0x0043F6A4 -- which is
// why the argument is not needed after 0x0043F547 and why this file keeps it in
// a local instead.
//
// The loop (0x0043F610..0x0043F6E7) walks two tables side by side: esi runs
// 0x00890E5C to 0x00890E98 by twelve and ebp runs 0x00892F20 by four, so there
// are five turns. The image gives the first as five triples of floats --
// (0, 0, 14), (-2.5, 0, 14), (2.5, 0, 14), (-5, 0, 14), (5, 0, 14) -- and the
// second as five words, 1, 2, 2, 3, 3.
//
// Each turn builds a thirty-two byte record on the stack at E-0x2C and appends
// it. Its eight words, by the instruction that writes each:
//
//   +0x00 0x0043F64B   the triple's first float
//   +0x04 0x0043F653   its second
//   +0x08 0x0043F65B   its third
//   +0x0C 0x0043F66A   the first shaped number times the triple's first float
//   +0x10 0x0043F672   the same times its second
//   +0x14 0x0043F67E   the second shaped number
//   +0x18 0x0043F682   the word out of 0x00892F20
//   +0x1C 0x0043F663   nfs::HashString("AIGoalRam"), recomputed every turn
//
// The two products are `fstp` to four-byte slots as well (0x0043F624 and
// 0x0043F63A), so they narrow too.
//
// The append is the inlined two-armed `insert` of a vector of thirty-two byte
// elements at this+0x10: +0x04 first, +0x08 end, +0x0C the end of the room. The
// arm at 0x0043F6A4 is taken when there is room -- the count and the capacity
// are compared with `jae`, unsigned -- and writes one record in place with
// nfs::stl::FillRecords_425b50 before raising the end by 0x20 itself; the
// arm at 0x0043F6C9 hands the work to 0x00434BF0, which raises the end on its
// own. A vector that has never been filled (first word null, 0x0043F67C) goes
// to the second arm without the capacity being looked at at all.
//
// The two dead words the first arm pushes under the three arguments -- the
// shaped number and the vector, 0x0043F6AB and 0x0043F6AC, cleaned together
// with the rest by `add esp,0x14` -- are not reproduced: 0x00425B50 reads
// [esp+0x4], [esp+0x8] and [esp+0xC] and nothing further.
//
// The MSVC exception frame and the state word it keeps at [esp+0x54] are not
// reproduced -- the module is built -fno-exceptions.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0043F120 -- the base constructor. Thiscall, nothing on the stack, bare
// `ret`, and it answers `this`. Not ours.
using BaseCtorFn = void* NFS_THISCALL(void* self);

// The two virtual slots on the way to the owner, both thiscall with nothing on
// the stack.
using AskFn = void* NFS_THISCALL(void* self);

// 0x005D59F0 -- nfs::stl::SortedFindValue8. Thiscall, one stack word,
// `ret 0x4`. Ours, hence CodeAt.
using FindValueFn = void* NFS_THISCALL(void* self, unsigned key);

// 0x005CC240 -- nfs::HashString. Cdecl over one word, bare `ret`. Ours, hence
// CodeAt.
using HashFn = unsigned(const char* text);

// 0x00425B50 -- nfs::stl::FillRecords_425b50. Cdecl over three words, bare
// `ret`. Ours, hence CodeAt.
using FillRecordsFn = void*(void* dest, unsigned count, const void* source);


constexpr auto kVtable = NFS_DATA_LOCATION(rdata_00892F34);
constexpr auto kName = NFS_DATA_LOCATION(rdata_00892F00);       // "AIGoalRam"
// a key, not an address
constexpr unsigned kOwnerKey = 0x004037e0u;
constexpr unsigned kFirstAttrib = 0xc146fc03u;
constexpr unsigned kSecondAttrib = 0x5c9f5f55u;

constexpr auto kRanks = NFS_DATA_LOCATION(rdata_00892F0C, 0x14);   // five words

// The record the loop appends, thirty-two bytes as the vector's stride says.
struct Record {
    float point[3];
    float scaled_first;
    float scaled_second;
    float span;
    int rank;
    unsigned tag;
};
static_assert(sizeof(Record) == 0x20, "the vector strides by thirty-two");

}  // namespace

void* NFS_THISCALL RollingBlockFormation_RollingBlockFormation(void* self, void* unused,
                                           void* source) {
    auto* const rolling_block_formation = static_cast<::nfs::attrib::RollingBlockFormation*>(self);
    (void)unused;

    ::nfs::Named<BaseCtorFn>(&::nfs::attrib::Construct_43f120)(self);
    rolling_block_formation->field_0 = NFS_LOCATION_ADDRESS(kVtable);

    // The slot at +0x08 of the second argument, then +0x1C of what it answers.
    AskFn* const ask = *reinterpret_cast<AskFn**>(
        *reinterpret_cast<unsigned char**>(source) + 0x08);
    void* const answered = ask(source);

    void* owner = nullptr;
    void* const holder = At<void*>(answered, 0x1c);
    if (holder != nullptr) {
        void* const found = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(holder, 0x04), CodeAddress(kOwnerKey));
        if (found != nullptr) {
            AskFn* const owner_of = *reinterpret_cast<AskFn**>(
                *reinterpret_cast<unsigned char**>(found) + 0x10);
            owner = owner_of(found);
        }
    }

    if (owner != nullptr) {
        void* first = GetValuePtr(owner, kFirstAttrib, 0);
        if (first == nullptr) {
            first = DefaultValuePtr(4);
        }
        ::nfs::StoreWord(self, 0x20, At<unsigned>(first, 0x00));

        void* second = GetValuePtr(owner, kSecondAttrib, 0);
        if (second == nullptr) {
            second = DefaultValuePtr(4);
        }
        ::nfs::StoreWord(self, 0x24, At<unsigned>(second, 0x00));
    } else {
        ::nfs::StoreWord(self, 0x20, 0x3f000000u);  // 0.5f
        ::nfs::StoreWord(self, 0x24, 0x40000000u);  // 2.0f
    }

    volatile float first_slot = static_cast<float>(
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) -
        static_cast<long double>(rolling_block_formation->field_20) *
            static_cast<long double>(NFS_OBJ(sharedFloat0p8)));
    const float shaped_first = first_slot;
    volatile float second_slot = static_cast<float>(
        static_cast<long double>(NFS_OBJ(earlySharedFloatTwo)) -
        static_cast<long double>(rolling_block_formation->field_20) *
            static_cast<long double>(NFS_OBJ(earlySharedFloatFive)));
    const float shaped_second = second_slot;

    // The original walks a cursor at the second float of each triple
    // (`mov esi,0x890e5c`) and never names the first; the barrier sits
    // where it does.
    const float* const points =
        ::nfs::OpaqueAt<const float>(NFS_AT(ramGoalOffsetRows, 0x4)) - 1;
    const int* const ranks = reinterpret_cast<const int*>(NFS_LOCATION_ADDRESS(kRanks));
    unsigned char* const vector = static_cast<unsigned char*>(self) + 0x10;

    for (unsigned turn = 0; turn < 5u; ++turn) {
        const float* const point = points + turn * 3u;

        Record record;
        volatile float scaled_first_slot = static_cast<float>(
            static_cast<long double>(shaped_first) * point[0]);
        volatile float scaled_second_slot = static_cast<float>(
            static_cast<long double>(shaped_first) * point[1]);

        std::memcpy(&record.point[0], &point[0], 4u);
        std::memcpy(&record.point[1], &point[1], 4u);
        std::memcpy(&record.point[2], &point[2], 4u);
        record.scaled_first = scaled_first_slot;
        record.scaled_second = scaled_second_slot;
        record.span = shaped_second;
        record.rank = ranks[turn];
        record.tag = ::nfs::Named<HashFn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kName)));

        unsigned char* const first = At<unsigned char*>(vector, 0x04);
        unsigned char* const end = At<unsigned char*>(vector, 0x08);
        const unsigned count =
            (first == nullptr) ? 0u : static_cast<unsigned>((end - first) >> 5);
        const unsigned room =
            (first == nullptr)
                ? 0u
                : static_cast<unsigned>(
                      (At<unsigned char*>(vector, 0x0c) - first) >> 5);

        if (first != nullptr && count < room) {
            ::nfs::Named<FillRecordsFn>(&::nfs::stl::FillRecords_425b50)(end, 1, &record);
            At<unsigned char*>(vector, 0x08) = end + 0x20;
        } else {
            reinterpret_cast<::nfs::containers::RecordSequence32*>(vector)->Insert(end, 1,
                                                         &record);
        }
    }

    rolling_block_formation->field_4 = 4;
    rolling_block_formation->field_8 = 2;
    rolling_block_formation->field_c = 1;
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0043f520, nfs::attrib::RollingBlockFormation_RollingBlockFormation);
NFS_DIAGNOSTIC_CODE(0x0043f520, nfs::attrib::RollingBlockFormation_RollingBlockFormation);
