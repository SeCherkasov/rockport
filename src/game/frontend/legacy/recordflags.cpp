#include "game/car/original_data/car_resource_slots.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL ElementForIndex_56f250(void* self, unsigned, unsigned index);
void* NFS_THISCALL FieldOrDefault_747ac0(void* self, void* key, void* fallback);
}  // namespace nfs::frontend



// 0x007012E0, 547 bytes, thiscall, `ret 0x8` -- `this` arrives in ecx (the one
// caller, 0x0071D080, sets it at 0x0071D21F) and the body never reads it, so
// it is carried unnamed. The two stack words are the source at [esp+0x14] and
// the answer at [esp+0x1C], both measured before the third register push.
//
// The frame, resolved mechanically (F is esp after `sub esp,0x8` and the three
// pushes; ebp is pushed at 0x00701331 and popped at 0x00701436, so everything
// between those two is one word deeper):
//   E-4 -- a scratch word, written at 0x007013C0 and 0x00701425 and read at
//     0x007013D7 and 0x0070143D.
//   E-5 -- a byte cleared at 0x0070130D and read at 0x007014D0. Nothing ever
//     raises it: it is a third flag whose only writer is the zero. It is kept
//     here because the read is real.
//   E-6 -- the second flag.
//   E+4 -- the first flag. MSVC put it in the incoming argument slot, which is
//     free because esi has held the source since 0x007012E5.
//
// The vtable slot at +0x3C takes no stack word of its own: 0x00701456 calls it
// with nothing pushed, and every `push` that looks like its argument is
// actually the second argument of the 0x0056F250 or 0x00747C40 that follows,
// laid down first because MSVC evaluates right to left. That is why the slot's
// answer is pushed after it returns and why the stack balances.
//
// The body reads eight fields out of the record set the source's slot +0xC8
// answers with, and turns them into three bits of +0x4 of the answer:
//   0x4C names the value looked up in the 13-entry table at 0x00902028.
//     Each row is a key/value pair; the count is at 0x00902090.
//     The value is the word the answer carries at +0x0.
//   0x4D raises bit 0x1.
//   0x69, 0x6A, 0x71 or 0x72, any one of them, raises bit 0x4.
//   0x48, 0x49, 0x4A or 0x4B, any one of them, raises bit 0x8.
//
// With no record set at all the body takes a different road to the same +0x0:
// the source's slot +0x3C indexes the 0xD0-byte table at 0x009B09D8 for a
// pointer at +0xCC, and 0x00747C40 is asked for the record with that pointer
// and the same 0x4C. No flag is raised on that road.
//
// The answer is one on every path.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct RecordFlagEntry {
    unsigned key;
    unsigned value;
};

struct RecordFlagTable {
    RecordFlagEntry entries[13];
    int count;
};

static_assert(sizeof(RecordFlagEntry) == 0x08);
static_assert(offsetof(RecordFlagEntry, value) == 0x04);
static_assert(offsetof(RecordFlagTable, count) == 0x68);
static_assert(sizeof(RecordFlagTable) == 0x6c);

struct alignas(16) RecordFlagStorage {
    unsigned char alignmentPrefix[8];
    RecordFlagTable table;
};
static_assert(offsetof(RecordFlagStorage, table) == 8);

[[gnu::used]] constinit RecordFlagStorage recordFlags{
    {},
    {
        {
            {0x0000d99au, 0x0001u}, {0x027ff2dcu, 0x0002u},
            {0x03f9e820u, 0x0004u}, {0x00136707u, 0x0008u},
            {0x02ddc8f0u, 0x0010u}, {0x713e201bu, 0x0020u},
            {0x79f61014u, 0x0040u}, {0x00163085u, 0x0080u},
            {0x73d2edd7u, 0x0100u}, {0x02837b47u, 0x0200u},
            {0x87ac789bu, 0x0400u}, {0x001b06b1u, 0x0800u},
            {0x027c3ebbu, 0x1000u},
        },
        13,
    },
};

const volatile RecordFlagTable& FlagTable() {
    return recordFlags.table;
}

// The 0xD0-byte table the fallback road indexes, and the registry it asks.
constexpr auto kRows = NFS_DATA_LOCATION(bss_009B09D8);
constexpr auto kRegistry = NFS_DATA_LOCATION(carPartTableCatalog);
// The key both roads hand to 0x00747AE0.
constexpr unsigned kFieldKey = 0xd68a7babu;

// Slot +0xC8 and slot +0x3C of the source: thiscall, no stack words.
using SlotFn = unsigned NFS_THISCALL(void* self);
using RecordsFn = void* NFS_THISCALL(void* self);
// 0x0056F250: thiscall, two stack words, `ret 0x8`. Ours:
// nfs::frontend::ElementForIndex_56f250.
using ElementFn = void* NFS_THISCALL(void* self, unsigned kind,
                                     unsigned index);
// 0x00747AE0: thiscall, two stack words, `ret 0x8`. Ours:
// nfs::frontend::FieldOrDefault_747ac0 -- 0x00747AC0's byte-identical twin.
using FieldFn = void* NFS_THISCALL(void* self, void* key, void* fallback);
// 0x00747C40: thiscall, five stack words, `ret 0x14`. Still the original's.
using LookupFn = void* NFS_THISCALL(void* registry, int model, int slot,
                                    unsigned key, void* cursor, int variant);

// 0x00701350 and 0x007014A3: the same walk over the same table.
__attribute__((always_inline)) inline bool ValueForKey(void* key,
                                                       void** out) {
    const auto& table = FlagTable();
    const unsigned keyBits = reinterpret_cast<unsigned>(key);
    const int count = table.count;
    for (int index = 0; index < count; ++index) {
        const auto& entry = table.entries[index];
        if (entry.key == keyBits) {
            *out = reinterpret_cast<void*>(entry.value);
            return true;
        }
    }
    return false;
}

inline unsigned SlotAt(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    void* const entry = *reinterpret_cast<void**>(table + offset);
    return reinterpret_cast<SlotFn*>(entry)(object);
}

inline void* RecordsAt(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    void* const entry = *reinterpret_cast<void**>(table + offset);
    return reinterpret_cast<RecordsFn*>(entry)(object);
}

}  // namespace

bool NFS_THISCALL SoundAI_GetCustomized(void* /*self*/, void* source,
                                         void* out) {
    void* const records = RecordsAt(source, 0xc8);

    Global<unsigned>(reinterpret_cast<unsigned>(out) + 4u) = 0u;
    unsigned char first = 0u;
    unsigned char second = 0u;
    // 0x0070130D: cleared here and read at 0x007014D0, and nothing between
    // the two ever raises it.
    const unsigned char third = 0u;

    if (records == nullptr) {
        // 0x00701454: no record set, so the row table answers instead.
        const unsigned index = SlotAt(source, 0x3c);
        // The word holds the table, not the table itself:
        // `mov ecx,DWORD PTR ds:0x9b09d8` at 0x0070145F, then
        // `[eax+ecx+0xcc]`.
        unsigned char* const rows = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kRows));
        void* const row = *reinterpret_cast<void**>(
            rows + index * 0xd0u + 0xccu);

        void* found = ::nfs::Named<LookupFn>(
            &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
                reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kRegistry)),
                static_cast<int>(SlotAt(source, 0x3c)), 0x4c,
                reinterpret_cast<unsigned>(row), nullptr, -1);
        if (found == nullptr) {
            return true;
        }

        found = ::nfs::Named<FieldFn>(&::nfs::frontend::FieldOrDefault_747ac0)(
            found, reinterpret_cast<void*>(kFieldKey), nullptr);
        ValueForKey(found, static_cast<void**>(out));
        return true;
    }

    void* named = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
        records, SlotAt(source, 0x3c), 0x4cu);
    if (named == nullptr) {
        return true;
    }

    named = ::nfs::Named<FieldFn>(&::nfs::frontend::FieldOrDefault_747ac0)(
        named, reinterpret_cast<void*>(kFieldKey), nullptr);
    ValueForKey(named, static_cast<void**>(out));

    if (::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(records, SlotAt(source, 0x3c),
                                              0x4du) != nullptr) {
        first = 1u;
    }

    {
        void* const a = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
            records, SlotAt(source, 0x3c), 0x69u);
        void* const b = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
            records, SlotAt(source, 0x3c), 0x6au);
        void* const c = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
            records, SlotAt(source, 0x3c), 0x71u);
        void* const d = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
            records, SlotAt(source, 0x3c), 0x72u);
        if (a != nullptr || b != nullptr || c != nullptr || d != nullptr) {
            second = 1u;
        }
    }

    unsigned char last = third;
    {
        void* const a = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
            records, SlotAt(source, 0x3c), 0x48u);
        void* const b = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
            records, SlotAt(source, 0x3c), 0x49u);
        void* const c = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
            records, SlotAt(source, 0x3c), 0x4au);
        void* const d = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
            records, SlotAt(source, 0x3c), 0x4bu);
        if (a != nullptr || b != nullptr || c != nullptr || d != nullptr) {
            last = 1u;
        }
    }

    // 0x007014D4: the answer is read back out of the frame, because ebx has
    // long since been taken for something else.
    unsigned& flags = Global<unsigned>(reinterpret_cast<unsigned>(out) + 4u);
    if (first != 0u) {
        flags |= 0x1u;
    }
    if (second != 0u) {
        flags |= 0x4u;
    }
    if (last != 0u) {
        flags |= 0x8u;
    }
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007012e0, nfs::frontend::SoundAI_GetCustomized);
NFS_DIAGNOSTIC_CODE(0x007012e0, nfs::frontend::SoundAI_GetCustomized);
