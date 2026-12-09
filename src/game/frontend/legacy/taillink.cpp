#include "game/race/status/race_publication.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "game/frontend/legacy/marker_record.h"
#include "core/preserve.h"
#include "game/frontend/legacy/class_008a1348.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::b16 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b16

// ============================================================== msvc ====

namespace nfs::frontend {

// =========================================================== unknown ====

using nfs::b16::At;
using nfs::b16::Bytes;
using nfs::b16::Global;

// ---------------------------------------------------------------- lists ----

// 0x005881F0. Splice a node onto the end of the list whose anchor is at +8 and
// whose tail pointer is at +0xC. The node's own hook sits four bytes into it,
// and +0x10 of the node is pointed at the object's +0x98.
//
// The old tail is read before the tail pointer is overwritten, because the
// node's back pointer is built out of it afterwards.
void* NFS_THISCALL Link_5881f0(void* self, void* node) {
    char* const entry = Bytes(node, 4);
    At<char*>(node, 0x10) = Bytes(self, 0x98);
    char* const tail = At<char*>(self, 0xc);
    char* const anchor = Bytes(self, 8);
    At<char*>(tail, 0) = entry;
    At<char*>(self, 0xc) = entry;
    At<char*>(entry, 4) = tail;
    At<char*>(entry, 0) = anchor;
    return entry;
}

// 0x005868E0, 21 callers. The same splice on a second list -- anchor at +0x10,
// tail at +0x14 -- plus the bookkeeping around it: a count at +0x1C, a "first"
// cursor at +0x28 with its flag at +0x20, and a "current" cursor at +0x24.
//
// A null node is turned into a null entry and then written through, exactly as
// the original does. That is a store to address 4 and it is left alone: the
// original crashes there too, and a check we invent is a difference.
void* NFS_THISCALL PushEntry_5868e0(void* self, void* node) {
    return static_cast<SliderRowList*>(self)->AppendDatum(node);
}

// 0x005DC930. A container with a fixed head and a spill area: indices below
// the count at +0 address twenty-byte records through the block at +0xC, and
// everything at or above it reads a pointer out of the object itself,
// starting at +0x10.
void* NFS_THISCALL SlotAt_5dc930(void* self, unsigned index) {
    const unsigned count = At<unsigned>(self, 0);
    if (index < count) {
        return At<char*>(self, 0xc) + index * 20u;
    }
    return At<void*>(self, 0x10u + (index - count) * 4u);
}

// ---------------------------------------------------- plain constructors ----

// 0x00588120. Table at 0x008A1348, one field kept, one cleared.
void* NFS_THISCALL Construct_588120(void* self, void* value) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A1348*>(self);
    obj->field_c = value;
    obj->field_10 = 0u;
    obj->field_0 = NFS_AT(rdata_008A1348);
    return self;
}

// 0x007412A0. Raise the word at +0 to one, but only from zero.
void NFS_THISCALL SetIfZero_7412a0(void* self) {
    if (At<unsigned>(self, 0) == 0u) {
        At<unsigned>(self, 0) = 1u;
    }
}

// ------------------------------------------------------- global-dependent ----

// 0x0056E360, the neighbour of 0x0056E340 and the same shape: bit 6 of the
// word at +0x12C of the object behind 0x0091CF90 picks between two members.
// Different offsets, though -- +0xD4 and +0x98 against the other one's +0xC0
// and +0x84 -- so neither can be derived from the other.
void* NFS_THISCALL MemberFor_56e360(void* self) {
    void* const holder = NFS_OBJ(bss_0091CF90, .field_00);
    const unsigned word = At<unsigned>(holder, 0x12c);
    return Bytes(self, ((word >> 6) & 1u) != 0u ? 0xd4u : 0x98u);
}

// 0x005DC7D0. Yes unless the word at +0x1964 of the object behind 0x0091E000
// is exactly one AND all three flag bytes are clear. The answer is a full
// dword -- the original leaves 1 in eax and only zeroes it on the last path.
unsigned NFS_THISCALL Idle_5dc7d0(void* self) {
    void* const holder = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (At<int>(holder, 0x1964) != 1) {
        return 1u;
    }
    if (At<unsigned char>(self, 0x21) != 0u) {
        return 1u;
    }
    if (At<unsigned char>(self, 0x1e) != 0u) {
        return 1u;
    }
    if (At<unsigned char>(self, 0x1d) != 0u) {
        return 1u;
    }
    return 0u;
}

// ---------------------------------------------------------- fixed tables ----

// 0x00576F10, 12 callers. Count the live records with both keys over the same
// table, which the original walks as twenty-one groups of three.
//
// The second key matches either exactly or through one special case: a zero
// asked for against a first key of 0xE. That case is written out three times
// in the original, once per unrolled record, and it is the same case each
// time.
unsigned NFS_THISCALL CountMatches_576f10(void* self, unsigned first,
                                          unsigned second) {
    FEMarkerRecord* record = FEMarkerRecordAt(self, 0);
    unsigned found = 0u;
    for (int slot = 0; slot < 0x3f; ++slot, record = FEMarkerRecordBytes(record, 12u)) {
        if (record->key_0 != first) {
            continue;
        }
        if (record->key_1 != second && !(second == 0u && first == 0xeu)) {
            continue;
        }
        if (record->active != 1u) {
            continue;
        }
        ++found;
    }
    return found;
}

// 0x007AECA0, 13 callers. Search the list anchored at +0x1B4 for a record that
// agrees with the key on one of two field pairs. Which pair is asked about is
// decided by the key's own byte at +0x1C on each visited node.
//
// The list is threaded four bytes into each node, so every pointer taken out
// of it is stepped back by four before the record at +0xC is read; a null
// stays null instead of becoming -4.
void* NFS_THISCALL FindNode_7aeca0(void* self, void* key) {
    return static_cast<CarCustomizeManager*>(self)->FindMatchingPart(
        static_cast<const SelectablePartRecord*>(key));
}

// 0x00628CB0. Record `index` of the 0x34-byte table at 0x0091F41C. `ret 4`
// with one stack argument and nothing in ecx: stdcall.
void* NFS_THISCALL RecordAt_628cb0(void* /*self*/, unsigned index) {
    return reinterpret_cast<char*>(NFS_AT(bss_0091F41C)) + index * 0x34u;
}



// 0x00514FB0. Store through the object at +0x2C and mark the owner dirty.
// A null owner does neither.
void SetField8c_514fb0(void* self, unsigned value) {
    if (self == nullptr) {
        return;
    }
    At<unsigned>(At<void*>(self, 0x2c), 0x8c) = value;
    At<unsigned>(self, 0x1c) |= 0x400000u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005881f0, nfs::frontend::Link_5881f0);
NFS_DIAGNOSTIC_CODE(0x005881f0, nfs::frontend::Link_5881f0);
NFS_BIND_CODE(0x005868e0, nfs::frontend::PushEntry_5868e0);
NFS_DIAGNOSTIC_CODE(0x005868e0, nfs::frontend::PushEntry_5868e0);
NFS_BIND_CODE(0x005dc930, nfs::frontend::SlotAt_5dc930);
NFS_DIAGNOSTIC_CODE(0x005dc930, nfs::frontend::SlotAt_5dc930);

NFS_BIND_CODE(0x00588120, nfs::frontend::Construct_588120);
NFS_DIAGNOSTIC_CODE(0x00588120, nfs::frontend::Construct_588120);
NFS_BIND_CODE(0x007412a0, nfs::frontend::SetIfZero_7412a0);
NFS_DIAGNOSTIC_CODE(0x007412a0, nfs::frontend::SetIfZero_7412a0);

NFS_BIND_CODE(0x0056e360, nfs::frontend::MemberFor_56e360);
NFS_DIAGNOSTIC_CODE(0x0056e360, nfs::frontend::MemberFor_56e360);
NFS_BIND_CODE(0x005dc7d0, nfs::frontend::Idle_5dc7d0);
NFS_DIAGNOSTIC_CODE(0x005dc7d0, nfs::frontend::Idle_5dc7d0);

NFS_BIND_CODE(0x00576f10, nfs::frontend::CountMatches_576f10);
NFS_DIAGNOSTIC_CODE(0x00576f10, nfs::frontend::CountMatches_576f10);
NFS_BIND_CODE(0x007aeca0, nfs::frontend::FindNode_7aeca0);
NFS_DIAGNOSTIC_CODE(0x007aeca0, nfs::frontend::FindNode_7aeca0);
NFS_BIND_CODE(0x00628cb0, nfs::frontend::RecordAt_628cb0);
NFS_DIAGNOSTIC_CODE(0x00628cb0, nfs::frontend::RecordAt_628cb0);
NFS_BIND_CODE(0x00514fb0, nfs::frontend::SetField8c_514fb0);
NFS_DIAGNOSTIC_CODE(0x00514fb0, nfs::frontend::SetField8c_514fb0);
