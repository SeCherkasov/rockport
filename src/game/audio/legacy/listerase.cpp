#include "game/memory/pools/fast_memory.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/legacy/class_008b1d20.h"
#include "game/audio/speech/speech_cache.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::sweep28 {

// A node of the intrusive list: next, prev, and the value the searches match.
struct ListNode {
    ListNode* next;
    ListNode* prev;
    void* value;
};

}  // namespace nfs::sweep28

namespace nfs::stl {

void NFS_THISCALL ListClear_705500(void* self);

}  // namespace nfs::stl

namespace nfs::sweep28 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070B300  104 bytes. Erasing the half-open run [first, last) from the
// intrusive list. When the run is the whole list the container's own clear is
// called instead; otherwise every node but the sentinel is unlinked and given
// back to the small-block pool, which is where the twelve-byte size comes
// from.
ListNode** NFS_THISCALL ListErase_70b300(void* self, ListNode** out,
                                         ListNode* first, ListNode* last) {
    ListNode* const head = At<ListNode*>(self, 0x04);
    if (first == head->next && last == head) {
        stl::ListClear_705500(self);
        *out = last;
        return out;
    }

    if (first != last) {
        ListNode* node = first;
        do {
            ListNode* const next = node->next;
            if (node != At<ListNode*>(self, 0x04)) {
                node->prev->next = next;
                node->next->prev = node->prev;
                memory::FastMemFree(reinterpret_cast<memory::FastMem*>(
                                        NFS_AT_INT(fastMemoryPool)),
                                    node, 0x0c, nullptr);
                --At<unsigned>(self, 0x08);
            }
            node = next;
        } while (node != last);
    }

    *out = last;
    return out;
}

// ---------------------------------------------------------------------------
// 0x0070B5E0  73 bytes. The first node in [first, last) whose value is the one
// the last argument points at, and then the remove_copy that closes the gap
// over it. Nothing found means the answer is `last`.
//
// 0x0067DD40 is the same body against the other copy of the remove_copy, and
// that copy is registered to the same implementation as this one's.
template <unsigned RemoveCopyAt>
ListNode** ListRemove(ListNode** out, ListNode* first, ListNode* last,
                      void** value) {
    if (first == last) {
        *out = first;
        return out;
    }

    const void* const wanted = *value;
    while (first->value != wanted) {
        first = first->next;
        if (first == last) {
            *out = first;
            return out;
        }
    }

    if (first == last) {
        *out = first;
        return out;
    }

    ::nfs::CodeAt<ListNode**(ListNode**, ListNode*, ListNode*, ListNode*,
                             void**)>(RemoveCopyAt)(
        out, first->next, last, first, value);
    return out;
}

// ---------------------------------------------------------------------------
// 0x0070C490  67 bytes. The wrapper over the pair: find the value in the list
// the object owns, and erase from there to the end when it was found.
void NFS_THISCALL ListRemoveKey_70c490(void* self, void* value) {
    auto* const obj = static_cast<::nfs::audio::Speech_Cache*>(self);
    void* const owner = obj->field_4;
    if (owner == nullptr) {
        return;
    }

    ListNode* const head = At<ListNode*>(owner, 0x04);
    ListNode* found = nullptr;
    ListRemove<0x00708f50u>(&found, head->next, head, &value);

    ListNode* const sentinel = At<ListNode*>(obj->field_4, 0x04);
    if (found == sentinel) {
        return;
    }

    ListNode* answer = nullptr;
    ListErase_70b300(obj->field_4, &answer, found, sentinel);
}

}  // namespace nfs::sweep28

namespace nfs::audio {

// ---------------------------------------------------------------------------
// 0x006FF560, 144 bytes. cdecl, bare `ret`, the answer 0, the fourth
// argument unused. The twelve-byte entries (data, size, ...) are packed
// into one block from the audio memory manager (0x004AC100, tag at
// 0x008B1CFC) as big as the sizes of those with data; `*out` keeps it.
// Each entry with data is copied in, points at its copy, and takes as its
// size what 0x00832ACE (cdecl) answers for it.
int Pack_6ff560(void** out, unsigned* entries, int count, void*) {
    unsigned* const end = entries + count * 3;
    unsigned total = 0u;
    for (unsigned* entry = entries; entry < end; entry += 3) {
        if (entry[0] != 0u) {
            total += entry[1];
        }
    }
    unsigned char* cursor = static_cast<unsigned char*>(
        ::nfs::audio::Alloc(
            total, reinterpret_cast<const char*>(NFS_AT(rdata_008B1CFC)),
            0u));
    *out = cursor;
    for (unsigned* entry = entries; entry < end; entry += 3) {
        const void* const data = reinterpret_cast<const void*>(entry[0]);
        if (data == nullptr) {
            continue;
        }
        const unsigned size = entry[1];
        ::nfs::CopyBlock(cursor, data, size);
        entry[0] = reinterpret_cast<unsigned>(cursor);
        cursor += size;
        entry[1] = MessageBankRecordTable::Insert(
            reinterpret_cast<void*>(entry[0]));
    }
    return 0;
}
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x006FF700. The table at +0x10 holds twelve-byte rows and its length is at
// +0x24. The row whose second word is the key answers with its third; no row
// leaves minus one.
int NFS_THISCALL ValueOfKey_6ff700(const void* self, unsigned key) {
    const auto* const object = static_cast<const Class_008B1D20*>(self);
    const int count = object->field_24;
    if (count <= 0) {
        return -1;
    }
    const char* const rows = object->field_10;
    for (int index = 0; index < count; ++index) {
        const char* const row = rows + static_cast<unsigned>(index) * 0xcu;
        if (At<unsigned>(row, 0x4) == key) {
            return At<int>(row, 0x8);
        }
    }
    return -1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070b300, nfs::sweep28::ListErase_70b300);
NFS_DIAGNOSTIC_CODE(0x0070b300, nfs::sweep28::ListErase_70b300);
NFS_BIND_CODE(0x0070b5e0, nfs::sweep28::ListRemove<0x00708f50u>);
NFS_DIAGNOSTIC_CODE(0x0070b5e0, nfs::sweep28::ListRemove<0x00708f50u>);
NFS_BIND_CODE(0x0070c490, nfs::sweep28::ListRemoveKey_70c490);
NFS_DIAGNOSTIC_CODE(0x0070c490, nfs::sweep28::ListRemoveKey_70c490);
NFS_BIND_CODE(0x006ff560, nfs::audio::Pack_6ff560);
NFS_DIAGNOSTIC_CODE(0x006ff560, nfs::audio::Pack_6ff560);
NFS_BIND_CODE(0x006ff700, nfs::audio::ValueOfKey_6ff700);
NFS_DIAGNOSTIC_CODE(0x006ff700, nfs::audio::ValueOfKey_6ff700);
