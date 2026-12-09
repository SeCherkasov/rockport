#include "game/array/element_lifetime.h"
#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/text/fewidestring.h"

#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/felist.h"
#include "game/frontend/legacy/fengine.h"
#include "game/frontend/legacy/fecodelistbox.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend

// One run of the plain functions from 0x005B4D50 to 0x005B6E70.
//
// The grid rectangle setters are owned by FECodeListBox. The remaining
// list and output-buffer operations use distinct layouts.
//
// The list has records (next at +4, previous at +8,
// text at +0xC, hash of that text at +0x10) with a hash table over it. The
// entries of the table are 0x10 bytes -- count at +4, head at +8, tail at
// +0xC -- and each entry node carries the record it stands for at +0xC.
//
// The fixed-capacity output buffer has base at +0, capacity at +4,
// position at +8. It never grows and never faults; when the write would not
// fit, the position moves anyway and the bytes are dropped, which is how the
// original counts the length it would have needed.
//
// 0x005B66C0, the helper the four text setters share, is replaced apart, in
// frontend/ownedtext.cpp; the note at the end of the file says why the
// setters here carry their own copy of it.

namespace nfs::frontend {
int CompareNoCase_5aeda0(const char* first, const char* second);
}  // namespace nfs::frontend

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::stl {
void NFS_THISCALL UnlinkAndPoison(void* self, unsigned* node);
}  // namespace nfs::stl

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// The CRT's allocator, reached one hop early. The original goes through the
// five-byte relays at 0x00652AC0, 0x00652AD0, 0x00652B00 and 0x00652B10, and
// all four of those are ours already: calling one by name would put our own
// jump in front of our own code, so the far end is used instead.
void* CrtAlloc(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

void CrtFree(void* block) { ::nfs::memory::runtime::Release(block); }

// The byte length of a C string, in the shape the original walks it: one past
// the terminator minus one past the start.
unsigned TextLength(const char* text) {
    const char* cursor = text;
    while (*cursor != '\0') {
        ++cursor;
    }
    return static_cast<unsigned>(cursor - text);
}

// The copy that goes with it, terminator included.
void TextCopy(char* destination, const char* source) {
    unsigned index = 0;
    do {
        destination[index] = source[index];
    } while (source[index++] != '\0');
}

// Whether two strings are equal byte for byte. The original unrolls this two
// characters at a time and turns the answer into -1/0/1 through `sbb`; only
// the zero of that is ever looked at.
bool TextEqual(const char* first, const char* second) {
    unsigned index = 0;
    for (;;) {
        const char left = first[index];
        if (left != second[index]) {
            return false;
        }
        if (left == '\0') {
            return true;
        }
        ++index;
    }
}

// The body the four field setters at 0x005B6710, 0x005B6730, 0x005B6750 and
// 0x005B6770 share: MSVC outlined it to 0x005B66C0 and gave it the address of
// the field in edi and the name in esi (see the end of the file). The four
// that are ours carry the body instead. The old block goes back
// unconditionally, without a null test.
void SetOwnedText(char** field, const char* name) {
    CrtFree(*field);
    *field = nullptr;
    if (name == nullptr) {
        return;
    }
    char* const block = static_cast<char*>(CrtAlloc(TextLength(name) + 1u));
    *field = block;
    TextCopy(block, name);
}

// The predicate that guards the second allocation of the two string setters
// at the end of the file: a small window of values with a hole in the middle
// of it. src/game/frontend/legacy/layout.cpp carries the same one under the name InWindow.
bool InWindow(unsigned value) {
    if (value < 0x200u || value > 0x204u) {
        return false;
    }
    return value != 0x203u;
}

}  // namespace

// --------------------------------------------------------- flat arrays ---

// 0x005B6630. The same records cleared in place, twelve bytes each.
void ClearRecords_5b6630(void* block, unsigned count) {
    ::nfs::FillBlock(block, 0u, count * 0xcu);
}

// --------------------------------------------------------- record lists ---

// 0x005B5470. The first record of the list at +0x64 whose stored hash matches
// the one of the name. The hash is recomputed on every step, as the original
// recomputes it -- it is not hoisted out of the loop there.
void* NFS_THISCALL FindByName_5b5470(void* self, const char* name) {
    void* node = At<void*>(self, 0x64);
    while (node != nullptr) {
        if (At<unsigned>(node, 0x10) == nfs::str::HashUpperUnsigned(name)) {
            break;
        }
        node = At<void*>(node, 0x4);
    }
    return node;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using UnlinkAndPoisonFn = decltype(::nfs::stl::UnlinkAndPoison);

// 0x005B5A30. Three separate jobs behind one entry, chosen by which of the
// two arguments is null.
//
// With no second record, the first is unlinked from wherever it is and put at
// the head of the list at +0x8; with no first, the second is. Both of those
// count up at +0x4 and take the tail at +0xC when it was empty.
//
// With both, the two records trade places. The original's swap is incomplete
// and is transcribed as it stands: it writes the first record's PREVIOUS link
// into the second record's NEXT field, and never writes the second record's
// previous link at all. The four fix-ups afterwards read the values it saved,
// so a reader of the neighbours sees a finished swap while the second record
// itself does not.
void NFS_THISCALL Relink_5b5a30(void* self, void* first, void* second) {
    if (first == nullptr) {
        ::nfs::Named<UnlinkAndPoisonFn>(&::nfs::stl::UnlinkAndPoison)(self,
                                               static_cast<unsigned*>(second));
        if (second == nullptr) {
            return;
        }
        void* const head = At<void*>(self, 0x8);
        At<void*>(second, 0x4) = head;
        if (head != nullptr) {
            At<void*>(head, 0x8) = second;
        }
        At<void*>(second, 0x8) = nullptr;
        const bool empty = At<void*>(self, 0xc) == nullptr;
        At<void*>(self, 0x8) = second;
        if (empty) {
            At<void*>(self, 0xc) = second;
        }
        At<unsigned>(self, 0x4) = At<unsigned>(self, 0x4) + 1;
        return;
    }
    if (second == nullptr) {
        ::nfs::Named<UnlinkAndPoisonFn>(&::nfs::stl::UnlinkAndPoison)(self,
                                               static_cast<unsigned*>(first));
        void* const head = At<void*>(self, 0x8);
        At<void*>(first, 0x4) = head;
        if (head != nullptr) {
            At<void*>(head, 0x8) = first;
        }
        At<void*>(first, 0x8) = nullptr;
        const bool empty = At<void*>(self, 0xc) == nullptr;
        At<void*>(self, 0x8) = first;
        if (empty) {
            At<void*>(self, 0xc) = first;
        }
        At<unsigned>(self, 0x4) = At<unsigned>(self, 0x4) + 1;
        return;
    }
    void* const secondNext = At<void*>(second, 0x4);
    void* const secondPrevious = At<void*>(second, 0x8);
    void* const firstPrevious = At<void*>(first, 0x8);
    void* const firstNext = At<void*>(first, 0x4);
    At<void*>(first, 0x4) = secondNext;
    At<void*>(first, 0x8) = secondPrevious;
    At<void*>(second, 0x4) = firstPrevious;
    if (At<void*>(self, 0x8) == second) {
        At<void*>(self, 0x8) = first;
    }
    if (At<void*>(self, 0x8) == first) {
        At<void*>(self, 0x8) = second;
    }
    if (At<void*>(self, 0xc) == second) {
        At<void*>(self, 0xc) = first;
    }
    if (At<void*>(self, 0xc) == first) {
        At<void*>(self, 0xc) = second;
    }
    if (secondNext != nullptr) {
        At<void*>(secondNext, 0x8) = first;
    }
    if (secondPrevious != nullptr) {
        At<void*>(secondPrevious, 0x4) = first;
    }
    if (firstNext != nullptr) {
        At<void*>(firstNext, 0x8) = second;
    }
    if (firstPrevious != nullptr) {
        At<void*>(firstPrevious, 0x4) = second;
    }
}


// ----------------------------------------------------------- hash table ---

// 0x005B5C30. Wrap a record in a table entry and hang the entry off the bucket
// its hash picks. The entry is 0x14 bytes wide but only five of them are
// written; 0xABADCAFE goes into both links first so that a use before the
// linking lands somewhere that says where it came from. The bucket the record
// belongs to is chosen even when the allocation failed, and the division is
// done unguarded -- a table of no buckets faults here in the original too.
void NFS_THISCALL AddToBucket_5b5c30(void* self, void* record) {
    void* entry = CrtAlloc(0x10u);
    if (entry != nullptr) {
        // Both slots are rewritten as pointers further down, so the poison
        // has to be stored as bytes: two writes of different types to one
        // place may be reordered, and then 0xABADCAFE outlives the link.
        ::nfs::StoreWord<unsigned>(entry, 0x4, 0xabadcafeu);
        ::nfs::StoreWord<unsigned>(entry, 0x8, 0xabadcafeu);
        At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A2C14, 0x8);
        At<void*>(entry, 0xc) = record;
    }
    const unsigned hash = At<unsigned>(record, 0x10);
    At<void*>(record, 0x14) = entry;
    const unsigned slot = hash % At<unsigned>(self, 0x4);
    unsigned char* const bucket =
        At<unsigned char*>(self, 0x8) + slot * 0x10u;
    void* const tail = At<void*>(bucket, 0xc);
    if (entry == nullptr) {
        return;
    }
    if (tail != nullptr) {
        void* const next = At<void*>(tail, 0x4);
        At<void*>(entry, 0x4) = next;
        if (next != nullptr) {
            At<void*>(next, 0x8) = entry;
        }
        At<void*>(entry, 0x8) = tail;
        At<void*>(tail, 0x4) = entry;
    } else {
        void* const head = At<void*>(bucket, 0x8);
        At<void*>(entry, 0x4) = head;
        if (head != nullptr) {
            At<void*>(head, 0x8) = entry;
        }
        At<void*>(entry, 0x8) = nullptr;
        At<void*>(bucket, 0x8) = entry;
    }
    if (At<void*>(bucket, 0xc) == tail) {
        At<void*>(bucket, 0xc) = entry;
    }
    At<unsigned>(bucket, 0x4) = At<unsigned>(bucket, 0x4) + 1;
}

// 0x005B5CC0. Put the record at the head of the list at +0x14/+0x18 and then
// hand it to the bucket. The original falls into 0x005B5C30 with a jump, so
// the record reaches it even when it was null and the list was left alone.
void NFS_THISCALL PushFront_5b5cc0(void* self, void* record) {
    if (record != nullptr) {
        void* const head = At<void*>(self, 0x14);
        At<void*>(record, 0x4) = head;
        if (head != nullptr) {
            At<void*>(head, 0x8) = record;
        }
        At<void*>(record, 0x8) = nullptr;
        const bool empty = At<void*>(self, 0x18) == nullptr;
        At<void*>(self, 0x14) = record;
        if (empty) {
            At<void*>(self, 0x18) = record;
        }
        At<unsigned>(self, 0x10) = At<unsigned>(self, 0x10) + 1;
    }
    AddToBucket_5b5c30(self, record);
}

// 0x005B5D00. The same at the tail.
void NFS_THISCALL PushBack_5b5d00(void* self, void* record) {
    void* const tail = At<void*>(self, 0x18);
    if (record != nullptr) {
        if (tail != nullptr) {
            void* const next = At<void*>(tail, 0x4);
            At<void*>(record, 0x4) = next;
            if (next != nullptr) {
                At<void*>(next, 0x8) = record;
            }
            At<void*>(record, 0x8) = tail;
            At<void*>(tail, 0x4) = record;
        } else {
            void* const head = At<void*>(self, 0x14);
            At<void*>(record, 0x4) = head;
            if (head != nullptr) {
                At<void*>(head, 0x8) = record;
            }
            At<void*>(record, 0x8) = nullptr;
            At<void*>(self, 0x14) = record;
        }
        if (At<void*>(self, 0x18) == tail) {
            At<void*>(self, 0x18) = record;
        }
        At<unsigned>(self, 0x10) = At<unsigned>(self, 0x10) + 1;
    }
    AddToBucket_5b5c30(self, record);
}

// 0x005B5D60. The same behind a record of the caller's choosing, and at the
// head when that one is null.
void NFS_THISCALL InsertAfter_5b5d60(void* self, void* place, void* record) {
    if (record != nullptr) {
        if (place != nullptr) {
            void* const next = At<void*>(place, 0x4);
            At<void*>(record, 0x4) = next;
            if (next != nullptr) {
                At<void*>(next, 0x8) = record;
            }
            At<void*>(record, 0x8) = place;
            At<void*>(place, 0x4) = record;
        } else {
            void* const head = At<void*>(self, 0x14);
            At<void*>(record, 0x4) = head;
            if (head != nullptr) {
                At<void*>(head, 0x8) = record;
            }
            At<void*>(record, 0x8) = nullptr;
            At<void*>(self, 0x14) = record;
        }
        if (At<void*>(self, 0x18) == place) {
            At<void*>(self, 0x18) = record;
        }
        At<unsigned>(self, 0x10) = At<unsigned>(self, 0x10) + 1;
    }
    AddToBucket_5b5c30(self, record);
}

// 0x005B5DC0. The lookup the table exists for: the bucket the name's hash
// picks, then the entries of it in order until one carries a record whose text
// matches exactly. Unlike FindByName_5b5b10 the comparison here is byte for
// byte, not case-folded, and the stored hash is not consulted a second time.
void* NFS_THISCALL Lookup_5b5dc0(void* self, const char* name) {
    unsigned char* const buckets = At<unsigned char*>(self, 0x8);
    if (buckets == nullptr) {
        return nullptr;
    }
    const unsigned slot =
        nfs::str::HashUpperUnsigned(name) % At<unsigned>(self, 0x4);
    void* entry = At<void*>(buckets + slot * 0x10u, 0x8);
    while (entry != nullptr) {
        void* const record = At<void*>(entry, 0xc);
        if (TextEqual(At<const char*>(record, 0xc), name)) {
            return record;
        }
        entry = At<void*>(entry, 0x4);
    }
    return nullptr;
}

// ------------------------------------------------------- record strings ---

// 0x005B59C0. Replace the text at +0xC and the hash of it at +0x10. The old
// block goes back to the CRT, a null name leaves the field null, and the hash
// is taken from the field afterwards -- so a failed allocation still rewrites
// it, from a null pointer, which HashUpperUnsigned answers for. The result
// says whether the copy happened.
bool NFS_THISCALL SetText_5b59c0(void* self, const char* name) {
    char*& text = At<char*>(self, 0xc);
    if (text != nullptr) {
        CrtFree(text);
        text = nullptr;
    }
    bool copied = false;
    if (name != nullptr) {
        char* const block =
            static_cast<char*>(CrtAlloc(TextLength(name) + 1u));
        text = block;
        if (block != nullptr) {
            TextCopy(block, name);
            copied = true;
        }
    }
    At<unsigned>(self, 0x10) = nfs::str::HashUpperUnsigned(text);
    return copied;
}

// 0x005B5BB0. The same pair of fields, written the other way round: the hash
// is cleared with the text rather than recomputed at the end, an empty name
// allocates nothing and answers false, and the hash is taken only on the path
// where the copy was made.
bool NFS_THISCALL SetText_5b5bb0(void* self, const char* name) {
    char*& text = At<char*>(self, 0xc);
    if (text != nullptr) {
        CrtFree(text);
        text = nullptr;
        At<unsigned>(self, 0x10) = 0u;
    }
    if (name == nullptr) {
        return false;
    }
    const unsigned length = TextLength(name);
    if (length != 0) {
        text = static_cast<char*>(CrtAlloc(length + 1u));
    }
    if (text == nullptr) {
        return false;
    }
    TextCopy(text, name);
    At<unsigned>(self, 0x10) = nfs::str::HashUpperUnsigned(text);
    return true;
}

// 0x005B6DF0. A third of the same shape, on an object whose text lives at +0x4
// and whose tag at +0x0 says whether that text is owned: only a tag inside the
// window frees the old block. The new one is never freed on failure and the
// field is written from the allocation's own answer, after the copy.
void NFS_THISCALL SetText_5b6df0(void* self, const char* name) {
    if (InWindow(At<unsigned>(self, 0x0))) {
        CrtFree(At<void*>(self, 0x4));
    }
    ::nfs::StoreWord<void*>(self, 0x4, nullptr);
    if (name == nullptr) {
        return;
    }
    char* const block = static_cast<char*>(CrtAlloc(TextLength(name) + 1u));
    TextCopy(block, name);
    At<char*>(self, 0x4) = block;
}

// 0x005B6710. The first of the four, and the only one that keeps a hash of
// what it stored, at +0x14.
void NFS_THISCALL SetName_5b6710(void* self, const char* name) {
    SetOwnedText(&At<char*>(self, 0x0), name);
    At<unsigned>(self, 0x14) = nfs::str::HashUpperUnsigned(At<char*>(self, 0x0));
}

// 0x005B6730, 0x005B6750 and 0x005B6770: the other three.
template <unsigned Field>
void NFS_THISCALL SetField(void* self, const char* name) {
    SetOwnedText(&At<char*>(self, Field), name);
}

// 0x005B6820. Walk the list at +0xC to the given position and set the text of
// what is there. Nothing guards the walk: a position past the end leaves a
// null and the setter is entered on it anyway, and the count the original
// keeps while walking is dead by the time it returns.
bool NFS_THISCALL SetNameAt_5b6820(void* self, const char* name,
                                   unsigned position) {
    void* node = At<void*>(self, 0xc);
    if (node != nullptr) {
        unsigned index = 0;
        while (index != position) {
            node = At<void*>(node, 0x4);
            ++index;
            if (node == nullptr) {
                break;
            }
        }
    }
    return SetText_5b59c0(node, name);
}

// 0x005B6850. The record at the given position of the same list, answered
// through its +0xC. A position beyond the count at +0x0 answers null; a
// position within it but beyond the list itself does not -- the walk ends on a
// null node and the field is read from it regardless, which is what the
// original does.
void* NFS_THISCALL ValueAt_5b6850(void* self, unsigned position) {
    if (position >= At<unsigned>(self, 0x0)) {
        return nullptr;
    }
    void* node = At<void*>(self, 0xc);
    if (node != nullptr) {
        unsigned index = 0;
        while (index != position) {
            node = At<void*>(node, 0x4);
            ++index;
            if (node == nullptr) {
                break;
            }
        }
    }
    return At<void*>(node, 0xc);
}

// ------------------------------------------------- the 0x1C-byte table ---

// 0x005B6890. The table of 0x1C-byte records at +0x24, count at +0x18, keyed
// by the word at +0x14 of each. The answer is the pointer at +0x18 of the
// record found, stepped by the second argument eight bytes at a time. The
// original also tests the index it found against -1 before using it; the test
// can never fire here, since the index only ever counts up from zero.
void* NFS_THISCALL SlotFor_5b6890(void* self, unsigned key, unsigned index) {
    const unsigned count = At<unsigned>(self, 0x18);
    if (count == 0) {
        return nullptr;
    }
    unsigned char* const records = At<unsigned char*>(self, 0x24);
    unsigned found = 0;
    while (At<unsigned>(records + found * 0x1cu, 0x14) != key) {
        ++found;
        if (found >= count) {
            return nullptr;
        }
    }
    return At<unsigned char*>(records + found * 0x1cu, 0x18) + index * 8u;
}

// 0x005B68E0. The index of the record in the same table whose key is the hash
// of the name, or -1.
int NFS_THISCALL IndexOfName_5b68e0(void* self, const char* name) {
    const unsigned hash = nfs::str::HashUpperUnsigned(name);
    const unsigned count = At<unsigned>(self, 0x18);
    if (count == 0) {
        return -1;
    }
    unsigned char* const records = At<unsigned char*>(self, 0x24);
    unsigned index = 0;
    while (At<unsigned>(records + index * 0x1cu, 0x14) != hash) {
        ++index;
        if (index >= count) {
            return -1;
        }
    }
    return static_cast<int>(index);
}

// 0x005B6920. The text at +0x8 of the record with that key, set from the same
// body as SetName_5b6710. As in SlotFor_5b6890, the -1 test the original makes
// on the index it found can never fire.
bool NFS_THISCALL SetTextFor_5b6920(void* self, unsigned key,
                                    const char* name) {
    const unsigned count = At<unsigned>(self, 0x18);
    if (count == 0) {
        return false;
    }
    unsigned char* const records = At<unsigned char*>(self, 0x24);
    unsigned found = 0;
    while (At<unsigned>(records + found * 0x1cu, 0x14) != key) {
        ++found;
        if (found >= count) {
            return false;
        }
    }
    SetOwnedText(&At<char*>(records + found * 0x1cu, 0x8), name);
    return true;
}

// ------------------------------------------------------- output buffers ---

// 0x005B6C70. Append a run of bytes to the buffer at +0x0, capacity at +0x4,
// position at +0x8. Nothing is written when there is no buffer, and nothing is
// written when the run would reach the capacity -- but the position moves in
// both cases, so it keeps counting the length that was asked for.
void NFS_THISCALL AppendBytes_5b6c70(void* self, const void* source,
                                     unsigned count) {
    unsigned char* const base = At<unsigned char*>(self, 0x0);
    if (base == nullptr) {
        At<unsigned>(self, 0x8) = At<unsigned>(self, 0x8) + count;
        return;
    }
    const unsigned capacity = At<unsigned>(self, 0x4);
    const unsigned position = At<unsigned>(self, 0x8);
    if (position + count < capacity) {
        ::nfs::CopyBlock(base + position, source, count);
    }
    At<unsigned>(self, 0x8) = At<unsigned>(self, 0x8) + count;
}

// 0x005B6CC0. The same for a C string, without its terminator, and answering
// the buffer so that appends can be chained -- which is what its callers do.
// A null or empty string moves nothing, the position included.
void* AppendText_5b6cc0(void* sink, const char* text) {
    if (text == nullptr) {
        return sink;
    }
    const unsigned count = TextLength(text);
    if (count == 0) {
        return sink;
    }
    unsigned char* const base = At<unsigned char*>(sink, 0x0);
    if (base != nullptr) {
        const unsigned capacity = At<unsigned>(sink, 0x4);
        const unsigned position = At<unsigned>(sink, 0x8);
        if (position + count < capacity) {
            ::nfs::CopyBlock(base + position, text, count);
        }
    }
    At<unsigned>(sink, 0x8) = At<unsigned>(sink, 0x8) + count;
    return sink;
}

// 0x005B6D20. One byte, with the same rule and one difference: the bound is
// tested against the position plus one rather than plus the count, so the last
// byte of the buffer is never written.
void AppendChar_5b6d20(void* sink, char value) {
    unsigned char* const base = At<unsigned char*>(sink, 0x0);
    if (base != nullptr) {
        const unsigned position = At<unsigned>(sink, 0x8);
        if (position + 1u < At<unsigned>(sink, 0x4)) {
            base[position] = static_cast<unsigned char>(value);
        }
    }
    At<unsigned>(sink, 0x8) = At<unsigned>(sink, 0x8) + 1;
}

// 0x005B6D50. The decimal digits of a number, through a buffer on the stack
// and then through the appender above. The scale is found by multiplying by
// ten until it passes the value and then dividing once, which means a value of
// zero produces no digits at all and appends an empty string.
void* AppendDecimal_5b6d50(void* sink, unsigned value) {
    char digits[12];
    unsigned scale = 1;
    if (value >= 1u) {
        do {
            scale *= 10u;
        } while (scale <= value);
    }
    scale /= 10u;
    unsigned written = 0;
    unsigned rest = value;
    while (scale != 0) {
        const unsigned digit = rest / scale;
        digits[written++] = static_cast<char>(digit + '0');
        rest -= digit * scale;
        scale /= 10u;
    }
    digits[written] = '\0';
    AppendText_5b6cc0(sink, digits);
    return sink;
}

// 0x005B6970. The wide-to-narrow copy at 0x005AFDA0 with the source taken from
// a holder rather than passed directly. The original rewrites its own argument
// slot and falls into that function with a jump.
void* NFS_STDCALL AppendWide_5b6970(void* destination, void** holder) {
    return ::nfs::CodeAt<void* NFS_STDCALL(void*, const void*)>(0x005afda0u)(
        destination, *holder);
}

// --------------------------------------------------- teardown and steps ---

// 0x005B5840. Copy one record's payload out of the ring the object keeps.
// The size of the payload is the byte at +0x1 of the object; the ring is
// entered through 0x005AECB0, which answers the link a key belongs to.
//
// Which of two links the bytes come from depends on which side of the limit at
// +0x4 -- a 24-bit field, sign-extended out of a word-and-a-byte -- the key
// falls. Below it the successor is preferred while its own key is still ahead
// of the one asked for; above it the predecessor is, while its key is behind.
// Either way the fallback is the link the lookup answered, at its +0x10.
void FEInterpNone(void* self, int key, void* out) {
    const int limit = static_cast<int>(At<unsigned>(self, 0x4) << 8) >> 8;
    const unsigned size = At<unsigned char>(self, 0x1);
    void* source;
    if (key <= limit) {
        void* const link =
            ::nfs::frontend::FEKeyTrack::LookupKey(
                static_cast<::nfs::frontend::FEKeyTrack*>(self), key);
        void* const next = At<void*>(link, 0x8);
        source = (next != nullptr && At<int>(link, 0xc) > key) ? next : link;
    } else {
        void* const link = ::nfs::frontend::FEKeyTrack::LookupKey(
            static_cast<::nfs::frontend::FEKeyTrack*>(self), limit - key);
        void* const previous = At<void*>(link, 0x4);
        source =
            (previous != nullptr && At<int>(link, 0xc) < key) ? previous : link;
    }
    ::nfs::CopyBlock(out, static_cast<unsigned char*>(source) + 0x10, size);
}

// 0x005B6790. Set the count at +0x0 and hang that many fresh entries off the
// list at +0xC/+0x10. The entries are 0x14 bytes, poisoned in the links and
// zeroed in the two fields past the class word, exactly as AddToBucket_5b5c30
// builds its own; an allocation that fails is skipped without stopping the
// loop and without counting up at +0x8.
void NFS_THISCALL Reserve_5b6790(void* self, unsigned count) {
    At<unsigned>(self, 0x0) = count;
    for (unsigned made = 0; made < At<unsigned>(self, 0x0); ++made) {
        void* const entry = CrtAlloc(0x14u);
        if (entry == nullptr) {
            continue;
        }
        ::nfs::StoreWord<unsigned>(entry, 0x4, 0xabadcafeu);
        ::nfs::StoreWord<unsigned>(entry, 0x8, 0xabadcafeu);
        At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A2C14, 0x18);
        At<void*>(entry, 0xc) = nullptr;
        At<void*>(entry, 0x10) = nullptr;
        void* const tail = At<void*>(self, 0x10);
        if (tail != nullptr) {
            void* const next = At<void*>(tail, 0x4);
            At<void*>(entry, 0x4) = next;
            if (next != nullptr) {
                At<void*>(next, 0x8) = entry;
            }
            At<void*>(entry, 0x8) = tail;
            At<void*>(tail, 0x4) = entry;
        } else {
            void* const head = At<void*>(self, 0xc);
            At<void*>(entry, 0x4) = head;
            if (head != nullptr) {
                At<void*>(head, 0x8) = entry;
            }
            At<void*>(entry, 0x8) = nullptr;
            At<void*>(self, 0xc) = entry;
        }
        if (At<void*>(self, 0x10) == tail) {
            At<void*>(self, 0x10) = entry;
        }
        At<unsigned>(self, 0x8) = At<unsigned>(self, 0x8) + 1;
    }
}

// ------------------------------------------------------------ destroy ---

// 0x005B6660 and 0x005B6E70: the compiler's vector-deleting destructor in the
// two widths this file needs. Bit 1 of the flag says the object is an array,
// whose count sits in the word in front of it, and bit 0 says the block is the
// caller's to free. The array path answers the block, one word in front of the
// object; the single path answers the object.
void* NFS_THISCALL Destroy_5b6660(void* self, unsigned flags) {
    if ((flags & 2u) != 0) {
        unsigned char* const block = static_cast<unsigned char*>(self) - 4;
        ::nfs::array::DestroyElements(
            self, 0x8u, At<int>(block, 0x0),
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(reinterpret_cast<void*>(&::nfs::frontend::FEWideString::DestroyStorage)));
        if ((flags & 1u) != 0) {
            CrtFree(block);
        }
        return block;
    }
    if (At<void*>(self, 0x0) != nullptr) {
        CrtFree(At<void*>(self, 0x0));
    }
    if ((flags & 1u) != 0) {
        CrtFree(self);
    }
    return self;
}

// 0x005B6E70. The same over 0xC-byte elements, and with the tag at +0x0
// deciding whether the text at +0x4 is the object's to free -- the same window
// SetText_5b6df0 tests. The field is cleared whether it was freed or not.
void* NFS_THISCALL Destroy_5b6e70(void* self, unsigned flags) {
    if ((flags & 2u) != 0) {
        unsigned char* const block = static_cast<unsigned char*>(self) - 4;
        ::nfs::array::DestroyElements(
            self, 0xcu, At<int>(block, 0x0),
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005b6dc0u)));
        if ((flags & 1u) != 0) {
            CrtFree(block);
        }
        return block;
    }
    if (InWindow(At<unsigned>(self, 0x0))) {
        CrtFree(At<void*>(self, 0x4));
    }
    At<void*>(self, 0x4) = nullptr;
    if ((flags & 1u) != 0) {
        CrtFree(self);
    }
    return self;
}

// ------------------------------------------------------ 0x005B66C0 ---
//
// 0x005B66C0 is the body the four setters above share, and MSVC gave it its
// arguments in edi and esi: the address of the field and the name, neither on
// the stack. It is replaced in frontend/ownedtext.cpp, which takes them
// through NFS_TAKE_ESI_EDI_CDECL_R. The five callers of it here -- the four
// setters and SetTextFor_5b6920 -- carry their own copy of the body instead;
// 0x005C0D00 and 0x005C0E20 (frontend/labelfile2.cpp, labelfile.cpp) call it
// by address with the registers loaded.

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b5470, nfs::frontend::FindByName_5b5470);
NFS_DIAGNOSTIC_CODE(0x005b5470, nfs::frontend::FindByName_5b5470);
NFS_BIND_CODE(0x005b5840, nfs::frontend::FEInterpNone);
NFS_DIAGNOSTIC_CODE(0x005b5840, nfs::frontend::FEInterpNone);
NFS_BIND_CODE(0x005b59c0, nfs::frontend::SetText_5b59c0);
NFS_DIAGNOSTIC_CODE(0x005b59c0, nfs::frontend::SetText_5b59c0);
NFS_BIND_CODE(0x005b5a30, nfs::frontend::Relink_5b5a30);
NFS_DIAGNOSTIC_CODE(0x005b5a30, nfs::frontend::Relink_5b5a30);
NFS_BIND_CODE(0x005b5bb0, nfs::frontend::SetText_5b5bb0);
NFS_DIAGNOSTIC_CODE(0x005b5bb0, nfs::frontend::SetText_5b5bb0);
NFS_BIND_CODE(0x005b5c30, nfs::frontend::AddToBucket_5b5c30);
NFS_DIAGNOSTIC_CODE(0x005b5c30, nfs::frontend::AddToBucket_5b5c30);
NFS_BIND_CODE(0x005b5cc0, nfs::frontend::PushFront_5b5cc0);
NFS_DIAGNOSTIC_CODE(0x005b5cc0, nfs::frontend::PushFront_5b5cc0);
NFS_BIND_CODE(0x005b5d00, nfs::frontend::PushBack_5b5d00);
NFS_DIAGNOSTIC_CODE(0x005b5d00, nfs::frontend::PushBack_5b5d00);
NFS_BIND_CODE(0x005b5d60, nfs::frontend::InsertAfter_5b5d60);
NFS_DIAGNOSTIC_CODE(0x005b5d60, nfs::frontend::InsertAfter_5b5d60);
NFS_BIND_CODE(0x005b5dc0, nfs::frontend::Lookup_5b5dc0);
NFS_DIAGNOSTIC_CODE(0x005b5dc0, nfs::frontend::Lookup_5b5dc0);
NFS_BIND_CODE(0x005b6630, nfs::frontend::ClearRecords_5b6630);
NFS_DIAGNOSTIC_CODE(0x005b6630, nfs::frontend::ClearRecords_5b6630);
NFS_BIND_CODE(0x005b6660, nfs::frontend::Destroy_5b6660);
NFS_DIAGNOSTIC_CODE(0x005b6660, nfs::frontend::Destroy_5b6660);
NFS_BIND_CODE(0x005b6710, nfs::frontend::SetName_5b6710);
NFS_DIAGNOSTIC_CODE(0x005b6710, nfs::frontend::SetName_5b6710);
NFS_BIND_CODE(0x005b6730, nfs::frontend::SetField<0x4>);
NFS_DIAGNOSTIC_CODE(0x005b6730, nfs::frontend::SetField<0x4>);
NFS_BIND_CODE(0x005b6750, nfs::frontend::SetField<0x8>);
NFS_DIAGNOSTIC_CODE(0x005b6750, nfs::frontend::SetField<0x8>);
NFS_BIND_CODE(0x005b6770, nfs::frontend::SetField<0xc>);
NFS_DIAGNOSTIC_CODE(0x005b6770, nfs::frontend::SetField<0xc>);
NFS_BIND_CODE(0x005b6790, nfs::frontend::Reserve_5b6790);
NFS_DIAGNOSTIC_CODE(0x005b6790, nfs::frontend::Reserve_5b6790);
NFS_BIND_CODE(0x005b6820, nfs::frontend::SetNameAt_5b6820);
NFS_DIAGNOSTIC_CODE(0x005b6820, nfs::frontend::SetNameAt_5b6820);
NFS_BIND_CODE(0x005b6850, nfs::frontend::ValueAt_5b6850);
NFS_DIAGNOSTIC_CODE(0x005b6850, nfs::frontend::ValueAt_5b6850);
NFS_BIND_CODE(0x005b6890, nfs::frontend::SlotFor_5b6890);
NFS_DIAGNOSTIC_CODE(0x005b6890, nfs::frontend::SlotFor_5b6890);
NFS_BIND_CODE(0x005b68e0, nfs::frontend::IndexOfName_5b68e0);
NFS_DIAGNOSTIC_CODE(0x005b68e0, nfs::frontend::IndexOfName_5b68e0);
NFS_BIND_CODE(0x005b6920, nfs::frontend::SetTextFor_5b6920);
NFS_DIAGNOSTIC_CODE(0x005b6920, nfs::frontend::SetTextFor_5b6920);
NFS_BIND_CODE(0x005b6970, nfs::frontend::AppendWide_5b6970);
NFS_DIAGNOSTIC_CODE(0x005b6970, nfs::frontend::AppendWide_5b6970);
NFS_BIND_CODE(0x005b6c70, nfs::frontend::AppendBytes_5b6c70);
NFS_DIAGNOSTIC_CODE(0x005b6c70, nfs::frontend::AppendBytes_5b6c70);
NFS_BIND_CODE(0x005b6cc0, nfs::frontend::AppendText_5b6cc0);
NFS_DIAGNOSTIC_CODE(0x005b6cc0, nfs::frontend::AppendText_5b6cc0);
NFS_BIND_CODE(0x005b6d20, nfs::frontend::AppendChar_5b6d20);
NFS_DIAGNOSTIC_CODE(0x005b6d20, nfs::frontend::AppendChar_5b6d20);
NFS_BIND_CODE(0x005b6d50, nfs::frontend::AppendDecimal_5b6d50);
NFS_DIAGNOSTIC_CODE(0x005b6d50, nfs::frontend::AppendDecimal_5b6d50);
NFS_BIND_CODE(0x005b6df0, nfs::frontend::SetText_5b6df0);
NFS_DIAGNOSTIC_CODE(0x005b6df0, nfs::frontend::SetText_5b6df0);
NFS_BIND_CODE(0x005b6e70, nfs::frontend::Destroy_5b6e70);
NFS_DIAGNOSTIC_CODE(0x005b6e70, nfs::frontend::Destroy_5b6e70);
