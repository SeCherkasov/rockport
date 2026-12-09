#include "game/audio/original_data/speech_dispatch_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_cache.h"
#include "game/audio/speech/speech_code_group_lists.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned NFS_THISCALL VacateSlot_705d50(void* self, unsigned slot, unsigned target);
}  // namespace nfs::audio



// Two bodies about letting go of something: one takes an entry out of an open
// addressing table, the other walks every table that could be pointing at a
// given object and drops the pointer.

namespace nfs::attrib {

using ::nfs::audio::SpeechCacheSlot;
using ::nfs::audio::SpeechCacheSlotAt;
using ::nfs::audio::SpeechCacheSlotBytes;
using ::nfs::audio::SpeechCacheFromTable;
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// --------------------------------------------------------------- 0x00708AE0
//
// thiscall, one stack argument, `ret 0x4`.
//
// The table is the same one 0x00705D50 serves, and the layout comes from
// there: entries at +0x00, sixteen bytes apart, how many of them at +0x04, how
// many are live at +0x08.  An entry is empty when the pointer at its own +0x08
// points back at the entry itself, which is the marker the whole family uses.
//
// Refusals first, and there are two of them: an index at or past the capacity
// answers null, and so does an entry that is already empty.  Only then is
// anything written.
//
// The entry is cleared -- both words and the self-pointer that marks it empty
// -- the live count is dropped by one, and then the run that the removal may
// have broken is repaired: 0x00705D50 is asked to vacate the home slot the
// removed key hashed to, and while it answers a slot inside the table it is
// asked again with that slot for both arguments.  The home slot is the key at
// the entry's +0x00 taken modulo the capacity, which is what the `xor edx,edx;
// div DWORD PTR [esi+0x4]` at 0x00708B3B computes; the quotient it also
// produces is thrown away.
//
// Two things in the original are dead and are named rather than copied.  The
// `cmp eax,ecx; sete bl` at 0x00708B10 and the second `cmp eax,ecx` at
// 0x00708B1A both ask whether the held pointer equals the entry, which the
// refusal above has already ruled out; and the word written to the frame slot
// at 0x00708B24 and 0x00708B2D is never read back.  The conditional is kept
// here because it is what the body says and it costs nothing; the dead store
// is not, because there is nothing for it to be stored into.
void* NFS_THISCALL ReleaseSlot_708ae0(void* self, unsigned slot) {
    // `this` is the part at +0x1C of Speech_Cache: 0x0070D1F0 calls
    // 0x00708AE0 at 0x0070D2B1 with ecx at +0x1C of its own `this`.
    auto* const obj = SpeechCacheFromTable(self);
    const unsigned capacity = obj->field_20;
    if (slot >= capacity) {
        return nullptr;
    }

    SpeechCacheSlot* const entry = SpeechCacheSlotAt(obj->field_1c, slot);
    if (entry->entry == entry) {
        return nullptr;
    }

    void* const held = entry->entry;
    void* const removed = (held == entry) ? nullptr : held;
    const unsigned key = (held == entry) ? 0u : entry->key_0;

    ::nfs::StoreWord<unsigned>(entry, offsetof(SpeechCacheSlot, key_0), 0u);
    __asm__ __volatile__("" : : : "memory");
    ::nfs::StoreWord<unsigned>(entry, offsetof(SpeechCacheSlot, key_1), 0u);
    __asm__ __volatile__("" : : : "memory");
    ::nfs::StoreWord<void*>(entry, offsetof(SpeechCacheSlot, entry), entry);
    __asm__ __volatile__("" : : : "memory");
    // 708B3B divides by the capacity reloaded after the slot writes.
    const unsigned home_slot = key % obj->field_20;
    __asm__ __volatile__("" : : "r"(home_slot) : "memory");
    // 708B3E..43 decrements the count after that division.
    ::nfs::StoreWord<unsigned>(&obj->field_24, 0, obj->field_24 - 1u);

    // 0x00705D50 is ours already (nfs::audio::VacateSlot_705d50); the
    // address is what the original calls, so CodeAt is the word for it.
    using VacateFn = unsigned NFS_THISCALL(void* self, unsigned slot,
                                           unsigned target);
    unsigned home =
        ::nfs::Named<VacateFn>(&::nfs::audio::VacateSlot_705d50)(self, home_slot, slot);
    while (home < obj->field_20) {
        home = ::nfs::Named<VacateFn>(&::nfs::audio::VacateSlot_705d50)(self, home, home);
    }
    return removed;
}

// --------------------------------------------------------------- 0x00709D80
//
// cdecl, one stack argument, bare `ret`.
//
// Every place that could be holding the given object at its own +0x0C has the
// pointer cleared.  The answer is how many were cleared, and only the four
// arrays are counted: the two single slots at the end clear without counting,
// which is the original's arithmetic and not a slip here.
//
// The refusal on a null argument is the first thing the body does -- `cmp
// ebp,ebx; je` at 0x00709D8C with ebx zeroed -- and nothing at all happens
// after it.  Without it every empty +0x0C in the game would match and be
// cleared and counted.
//
// The four code-group lists start at the +8 slot of each twenty-byte record.
// The original cursor ends at 0x009933E8, in the unrelated event-list object.
// Use the owning array count and keep both guards in front of a walk: a null
// begin, and a length of zero computed as `(end - begin) >> 2`.
//
// One turn of the inner walk is worth naming.  When an element matches, the
// original clears it, counts it, and jumps to the loop's foot WITHOUT
// advancing the cursor (0x00709DC1 skips the `add esi,0x4` at 0x00709DC3), so
// the same element is looked at a second time -- and takes the other branch,
// because its +0x0C is now null.  It is written that way here rather than
// straightened, because the second look is a second load of the element and
// the end pointer is re-read for the test either way.
int DropReferences_709d80(void* target) {
    if (target == nullptr) {
        return 0;
    }

    int cleared = 0;

    for (unsigned index = 0; index < audio::SpeechCodeGroupListCount; ++index) {
        const Address table = audio::SpeechCodeGroupFirstSlot(index);
        unsigned char* const begin = Global<unsigned char*>(table + 0x00u);
        if (begin == nullptr) {
            continue;
        }
        unsigned char* end = Global<unsigned char*>(table + 0x04u);
        if (static_cast<unsigned>((end - begin) >> 2) == 0) {
            continue;
        }

        end = Global<unsigned char*>(table + 0x04u);
        unsigned char* cursor = begin;
        if (cursor == end) {
            continue;
        }
        do {
            void* const element = *reinterpret_cast<void**>(cursor);
            void* const held = At<void*>(element, 0x0c);
            if (held != nullptr && held == target) {
                At<void*>(element, 0x0c) = nullptr;
                ++cleared;
            } else {
                cursor += 4;
            }
        } while (cursor != Global<unsigned char*>(table + 0x04u));
    }

    void* const single = Global<void*>(NFS_AT(publishedSpeechRegistry));
    if (single != nullptr && At<void*>(single, 0x0c) == target) {
        At<void*>(single, 0x0c) = nullptr;
    }

    // No guard on this one: the original dereferences 0x00992230 outright and
    // only then asks whether the slot it holds is there.
    void* const slot = At<void*>(Global<void*>(NFS_AT(bss_00992230)), 0x88);
    if (slot != nullptr) {
        void* const held = At<void*>(slot, 0x0c);
        if (held != nullptr && held == target) {
            At<void*>(slot, 0x0c) = nullptr;
        }
    }

    return cleared;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00708ae0, nfs::attrib::ReleaseSlot_708ae0);
NFS_DIAGNOSTIC_CODE(0x00708ae0, nfs::attrib::ReleaseSlot_708ae0);
NFS_BIND_CODE(0x00709d80, nfs::attrib::DropReferences_709d80);
NFS_DIAGNOSTIC_CODE(0x00709d80, nfs::attrib::DropReferences_709d80);
