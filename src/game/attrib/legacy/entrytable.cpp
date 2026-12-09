#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/speech/speech_cache_pool.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/attrib/instances/attrib.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_cache.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/speech/speech_speechsampledata.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void DumpPool_464a30(int pool_index, int first, int last);
}  // namespace nfs::memory



// Three bodies that work the same table of entries the sweep in
// src/game/attrib/legacy/idleentries.cpp works, and reach the attribute system the
// same way it does.
//
// The table is the pair at +0x1C of the owning object: a pointer to the slots
// at +0x00 and how many there are at +0x04, with slots of sixteen bytes. A
// slot is empty when the pointer at its +0x08 is the slot's own address, and
// the `sete`/`dec`/`and` of the original turns that mark into a null. The two
// loops that do nothing but skip empty slots are written out as one helper,
// because the original's own two copies differ only in where they start.
//
// Every entry carries the identity of a collection at its +0x10, and the way
// from that identity to a collection key runs through 0x004CB270 on the table
// at 0x009933F0 -- exactly the step idleentries.cpp takes. What comes back is
// a KEY, so the bind that follows is 0x004B8880, the by-key bind of class
// 0xC593DD47.
//
// Opening a handle and releasing it at once is not a no-op: the bind is what
// takes a reference on the collection, so a collection that has gone stale is
// reloaded and re-counted by the pair. Two of the three bodies here do nothing
// else with the handles they open.
//
// The exception frames of 0x00704390 and 0x00707610 are not reproduced -- the
// module is built -fno-exceptions and their one job is to take the handle
// apart on a throw this build cannot produce -- and the state words of those
// frames go with them. 0x0070D1F0 has no frame of its own to begin with.

namespace nfs::attrib {
using ::nfs::audio::SpeechCacheSlot;
using ::nfs::audio::SpeechCacheSlotAt;
using ::nfs::audio::SpeechCacheSlotBytes;
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) { return *reinterpret_cast<float*>(address); }

// 0x004B8880, CollectionHandle::BindSpeech. Originally an address call, not
// OriginalAt. Thiscall, three stack arguments, `ret 0xC`. Its class is
// 0xC593DD47 and its fallback record is twenty-eight bytes wide.

// 0x00454810 Attrib_GetValuePtr -- thiscall, two stack arguments, `ret 0x8`.
// Ours since attrib/attrib.cpp, hence CodeAt.

// 0x006269B0 Attrib_DefaultValuePtr -- cdecl, one argument, bare `ret`. Ours
// since attrib/defaults.cpp, hence CodeAt.

// 0x00708AE0 -- not restored. Thiscall, one stack argument, `ret 0x4`; the
// table is the object and the index is the argument.
using EraseFn = unsigned NFS_THISCALL(void* table, unsigned index);

// 0x00464A30, ours (memory/heapdebug.cpp, DumpPool_464a30) -- cdecl, three
// stack arguments, bare `ret`.
using DumpPoolFn = void(int pool_index, int first, int last);

// The slot at an index, and the entry behind it. An empty slot answers null,
// which is the `sete`/`dec`/`and` written out.
inline SpeechCacheSlot* SlotAt(void* table, unsigned index) {
    return SpeechCacheSlotAt(At<void*>(table, 0x00u), index);
}

inline void* EntryOf(SpeechCacheSlot* slot) {
    void* const held = slot->entry;
    return held == static_cast<void*>(slot) ? nullptr : held;
}

// The first index at or after `from` whose slot is not empty, or the count
// when there is none.
inline unsigned NextOccupied(void* table, unsigned from) {
    const unsigned count = At<unsigned>(table, 0x04u);
    if (from >= count) { return from; }

    unsigned index = from;
    SpeechCacheSlot* slot = SlotAt(table, from);
    do {
        if (slot->entry != static_cast<void*>(slot)) { break; }
        ++index;
        slot = SpeechCacheSlotBytes(slot, 0x10u);
    } while (index < count);
    return index;
}

// The pair every one of the three bodies makes: bind a handle by the key the
// identity table answers for the entry's +0x10, and let it go again.
void TouchCollectionOf(void* entry) {
    CollectionHandle handle;
    const auto* sample = static_cast<::nfs::audio::Speech_SpeechSampleData*>(entry);
    CollectionHandle::BindSpeech(&handle, SpeechHashIDMap::Lookup(sample->field_10));
    HandleRelease(&handle);
}

}  // namespace

// 0x00704390, 252 bytes, cdecl, one stack argument, bare `ret`. The answer is
// a float and it comes back in st(0).
//
// How long the record has left, in whatever unit 0x00890984 -- 0.00025f, one
// four-thousandth -- turns the tick difference into. The limit is the
// attribute 0xDB3BD2F3 of the record's own collection, and the tick the record
// was stamped with is its word at +0x18; the running tick is the global at
// 0x00925AE8.
//
// Two answers are -1.0f and they are the same word, 0xBF800000, reached by two
// different roads: 0x00704417 loads it from 0x00890DA8 when the limit is not
// above zero, and 0x00704451 writes it into the slot when the time is already
// up. Both are written out here rather than folded, because the first road
// never computes the difference at all.
//
// The two comparisons take opposite sides on an unordered pair, and the
// original says so with its masks. 0x00704401 is `test ah,0x41` with `jp`:
// C3 and C0 together, so "greater" and "unordered" share a parity and the
// jump carries both -- that is `!(limit <= 0.0f)`, which is what `<=` gives
// here with a NaN falling through to the far side. 0x0070444C is
// `test ah,0x1` with `jne`: C0 alone, set for "less" and for "unordered"
// alike, so the fall-through is the plain `elapsed >= limit`.
//
// The limit is moved into its slot as a word and read back as a float
// (0x007043EF, 0x007043F5); that is two types over one place, so the move is
// made with StoreWord rather than through the type.
//
// The difference is computed on the coprocessor's own stack at full width --
// `fild`, then `fmul` against a narrow constant -- and only the answer is
// narrowed, by the `fstp DWORD PTR` at 0x00704461. The volatile slot below is
// what forces that narrowing; a plain float would leave the value wide at -O3.
float RemainingTime_704390(void* record) {
    CollectionHandle handle;
    CollectionHandle::BindSpeech(
        &handle, SpeechHashIDMap::Lookup(At<unsigned>(record, 0x08u)));

    const unsigned* value =
        static_cast<const unsigned*>(handle.ValuePointer(0xdb3bd2f3u, 0));
    if (value == nullptr) {
        value = static_cast<const unsigned*>(DefaultValuePtr(4u));
    }

    float limit;
    ::nfs::StoreWord(&limit, 0u, *value);

    if (limit <= Constant(NFS_AT(sharedFloatZero))) {
        HandleRelease(&handle);
        return Constant(NFS_AT(earlySharedFloatNegativeOne));
    }

    const long double elapsed =
        static_cast<long double>(static_cast<int>(
            Global<unsigned>(NFS_AT(publishedWorldClockTicks)) - At<unsigned>(record, 0x18u))) *
        Constant(NFS_AT(sharedQuarterMillisecond));

    volatile float answer;
    if (elapsed >= limit) {
        answer = -1.0f;
    } else {
        answer = static_cast<float>(limit - elapsed);
    }

    HandleRelease(&handle);
    return answer;
}

// 0x00707610, 277 bytes, thiscall, no stack arguments, bare `ret`. Nothing is
// answered: 0x00709F00, its one caller, zeroes eax straight after the call.
//
// A walk over every occupied slot of the table, opening a handle on the
// collection each entry names and closing it again. The bind here is not the
// by-key bind the other two bodies use: the collection is looked up by hand
// (Attrib_FindCollection at 0x00455FD0, class 0xC593DD47) and the handle is
// set up with Attrib_HandleInit at 0x00452380, with the twenty-eight byte
// block of zeros standing in when the collection carries no data of its own.
// That is the speech binding policy written out one step at a time, and
// the original writes it out rather than calling it.
//
// The dump at the head is the heap pool named by the global at 0x00901BC8,
// asked for its whole range: `first` nought and `last` 0x7FFFFFFF.
void NFS_THISCALL Speech_Cache_DebugPrintAllocations(void* self) {
    ::nfs::Named<DumpPoolFn>(&::nfs::memory::DumpPool_464a30)(Global<int>(::nfs::audio::SpeechCachePoolAddress()), 0, 0x7fffffff);

    void* const table = static_cast<unsigned char*>(self) + 0x1cu;

    unsigned index = NextOccupied(table, 0);

    for (;;) {
        if (index >= At<unsigned>(table, 0x04u)) { break; }

        SpeechCacheSlot* const slot = SlotAt(table, index);
        if (slot->entry == static_cast<void*>(slot)) { break; }

        void* const entry = EntryOf(SlotAt(table, index));

        CollectionHandle handle;
        HandleInit(&handle,
                   FindCollection(0xc593dd47u, SpeechHashIDMap::Lookup(
                       static_cast<::nfs::audio::Speech_SpeechSampleData*>(entry)->field_10)),
                   0, nullptr);
        if (handle.base == 0) {
            handle.base = reinterpret_cast<unsigned>(DefaultValuePtr(0x1cu));
        }

        index = NextOccupied(table, index + 1u);
        HandleRelease(&handle);
    }
}

// 0x0070D1F0, 253 bytes, thiscall, one stack argument, `ret 0x4`. Nothing is
// answered: neither 0x0070E680 nor 0x00711B90 reads eax after the call.
//
// Take one named entry out of the table. The argument is the entry itself, and
// the walk exists only to find the index it sits at -- the comparison at
// 0x0070D276 is against the argument, not against a key.
//
// The byte at 0x00992295 gates the two touches, one before the walk and one
// after the entry is gone, and the entry both of them name is the ARGUMENT's
// +0x10 in each case, which is why the second one still works after the slot
// has been erased.
//
// The entry is let go only when its byte at +0x18 is clear, and letting go
// ends the body: the original does not carry the walk on past the erase. An
// entry found with that byte set, or a slot that turns out empty, ends it just
// as quietly.
void NFS_THISCALL DropEntry_70d1f0(void* self, void* entry) {
    if (::nfs::audio::SpeechCache::DiagnosticsEnabled()) {
        TouchCollectionOf(entry);
    }

    auto* const cache = static_cast<::nfs::audio::Speech_Cache*>(self);
    void* const table = &cache->field_1c;

    unsigned index = NextOccupied(table, 0);

    for (;;) {
        if (index >= cache->field_20) { return; }

        SpeechCacheSlot* const slot = SlotAt(table, index);
        if (slot->entry == static_cast<void*>(slot)) { return; }

        void* const held = EntryOf(SlotAt(table, index));
        if (held == entry && static_cast<::nfs::audio::Speech_SpeechSampleData*>(held)->field_18 == 0) { break; }

        index = NextOccupied(table, index + 1u);
    }

    ::nfs::audio::Free_700120(
        &::nfs::audio::SharedSpeechCache(), entry);
    ::nfs::CodeAt<EraseFn>(0x00708ae0u)(table, index);

    if (::nfs::audio::SpeechCache::DiagnosticsEnabled()) {
        TouchCollectionOf(entry);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00704390, nfs::attrib::RemainingTime_704390);
NFS_DIAGNOSTIC_CODE(0x00704390, nfs::attrib::RemainingTime_704390);
NFS_BIND_CODE(0x00707610, nfs::attrib::Speech_Cache_DebugPrintAllocations);
NFS_DIAGNOSTIC_CODE(0x00707610, nfs::attrib::Speech_Cache_DebugPrintAllocations);
NFS_BIND_CODE(0x0070d1f0, nfs::attrib::DropEntry_70d1f0);
NFS_DIAGNOSTIC_CODE(0x0070d1f0, nfs::attrib::DropEntry_70d1f0);
