#include "game/audio/controllers/frontend_master_volume.h"
#include "game/frontend/career/unlock_records.h"
#include "core/hook.h"
#include "game/frontend/text/font_style_presets.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/iconpanel.h"
#include "game/frontend/widgets/iconscroller.h"
#include "game/frontend/widgets/scrollerina.h"
#include "game/frontend/widgets/race_information.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::straight {

void NFS_THISCALL ClearRun_576bd0(void* self);

}  // namespace nfs::straight

namespace nfs::sweep08 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The intrusive list idiom used throughout this range: the stored "next"
// (or "prev") pointer is offset +4 from a node's real identity. Adjusting a
// raw stored value maps 0 to null and anything else to itself minus 4; the
// list's own head slot address is adjusted the same way to make the
// sentinel comparison, so an empty list has node == sentinel immediately.
void* Adjust(void* raw) {
    return raw ? static_cast<unsigned char*>(raw) - 4 : nullptr;
}

void* NextRaw(void* node) {
    return At<void*>(node, 4);
}

}  // namespace

// ---------------------------------------------------------------------
// Constructors / field-init bodies
// ---------------------------------------------------------------------


// 0x005896F0 and 0x00589150 -- the same fifteen-field record constructor
// (three floats, a byte flag, two more zeroed bytes, and eight trailing
// zeroed dwords) with two different vtable pointers.
void NFS_THISCALL Construct_5896f0(void* self, unsigned char flag) {
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0xc38a0000u;
    At<unsigned>(self, 0x20) = 0xc1200000u;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = flag;
    At<unsigned char>(self, 0x29) = 0;
    At<unsigned char>(self, 0x2a) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x44) = 0;
    At<unsigned>(self, 0x48) = 0;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1490, 0x78);
}
NFS_BIND_CODE(0x005896F0, nfs::sweep08::Construct_5896f0);
NFS_DIAGNOSTIC_CODE(0x005896F0, nfs::sweep08::Construct_5896f0);


// 0x005890B0 -- the same record shape as above but only through +0x2A, with
// two more byte arguments instead of the trailing eight-dword tail.
void NFS_THISCALL Construct_5890b0(void* self, unsigned value, unsigned char a, unsigned char b) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089B890);
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0xc38a0000u;
    At<unsigned>(self, 0x20) = 0xc1200000u;
    At<unsigned>(self, 0x24) = value;
    At<unsigned char>(self, 0x28) = a;
    At<unsigned char>(self, 0x29) = b;
    At<unsigned char>(self, 0x2a) = 0;
}
NFS_BIND_CODE(0x005890B0, nfs::sweep08::Construct_5890b0);
NFS_DIAGNOSTIC_CODE(0x005890B0, nfs::sweep08::Construct_5890b0);

// 0x0059D460 -- an intrusive-list head self-initialised to empty at +0x08,
// then a handful of scalar fields; the constructor argument is stored twice
// (+0x10 and +0x30).
void NFS_THISCALL Construct_59d460(void* self, unsigned value) {
    unsigned char* link = static_cast<unsigned char*>(self) + 8;
    At<unsigned char*>(link, 0) = link;
    At<unsigned char*>(link, 4) = link;
    At<unsigned>(self, 0x10) = value;
    At<unsigned>(self, 0x18) = 0x20;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1F2C, 0x54);
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x30) = value;
}
NFS_BIND_CODE(0x0059D460, nfs::sweep08::Construct_59d460);
NFS_DIAGNOSTIC_CODE(0x0059D460, nfs::sweep08::Construct_59d460);

// 0x0059C990 -- the same self-initialised list head at +0x08, plus three
// constructor arguments stored at +0x10, +0x18 and +0x1C.
void NFS_THISCALL Construct_59c990(void* self, unsigned a, unsigned b, unsigned c) {
    unsigned char* link = static_cast<unsigned char*>(self) + 8;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    At<unsigned char*>(link, 0) = link;
    At<unsigned char*>(link, 4) = link;
    At<unsigned>(self, 0x10) = a;
    At<unsigned>(self, 0x1c) = c;
    At<unsigned>(self, 0x18) = b;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
}
NFS_BIND_CODE(0x0059C990, nfs::sweep08::Construct_59c990);
NFS_DIAGNOSTIC_CODE(0x0059C990, nfs::sweep08::Construct_59c990);

// 0x0059D4D0 -- the same list-head-at-+0x14 shape with three scalar
// constructor arguments stored at +0x00, +0x04 and +0x08.
void NFS_THISCALL Construct_59d4d0(void* self, unsigned a, unsigned b, unsigned c) {
    At<unsigned>(self, 0x0) = a;
    At<unsigned>(self, 0x4) = b;
    At<unsigned>(self, 0x8) = c;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    unsigned char* link = static_cast<unsigned char*>(self) + 0x14;
    At<unsigned char*>(link, 0) = link;
    At<unsigned char*>(link, 4) = link;
}
NFS_BIND_CODE(0x0059D4D0, nfs::sweep08::Construct_59d4d0);
NFS_DIAGNOSTIC_CODE(0x0059D4D0, nfs::sweep08::Construct_59d4d0);


// 0x00543750 and 0x00542240 -- the same "self-initialised list at +0x0C,
// flag byte at +0x14, vtable pointer at +0x00" shape with two different
// vtables.
void NFS_THISCALL Construct_543750(void* self) {
    unsigned char* link = static_cast<unsigned char*>(self) + 0xc;
    At<unsigned char*>(link, 0) = link;
    At<unsigned char*>(link, 4) = link;
    At<unsigned char>(self, 0x14) = 1;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089E458, 0x8);
}
NFS_BIND_CODE(0x00543750, nfs::sweep08::Construct_543750);
NFS_DIAGNOSTIC_CODE(0x00543750, nfs::sweep08::Construct_543750);

void NFS_THISCALL Construct_542240(void* self) {
    unsigned char* link = static_cast<unsigned char*>(self) + 0xc;
    At<unsigned char*>(link, 0) = link;
    At<unsigned char*>(link, 4) = link;
    At<unsigned char>(self, 0x14) = 1;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089E398, 0xc);
}
NFS_BIND_CODE(0x00542240, nfs::sweep08::Construct_542240);
NFS_DIAGNOSTIC_CODE(0x00542240, nfs::sweep08::Construct_542240);


// 0x00588170 -- an argument stored at +0x0C, a zeroed dword at +0x10, and a
// vtable pointer.
void NFS_THISCALL Construct_588170(void* self, unsigned value) {
    At<unsigned>(self, 0xc) = value;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1348, 0x8);
}
NFS_BIND_CODE(0x00588170, nfs::sweep08::Construct_588170);
NFS_DIAGNOSTIC_CODE(0x00588170, nfs::sweep08::Construct_588170);

// 0x00579650 -- byte-field defaults (three states default to 1, two default
// to 3, the rest to 0/2).
void NFS_THISCALL Construct_579650(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned char>(self, 0x7) = 3;
    At<unsigned char>(self, 0x8) = 1;
    At<unsigned char>(self, 0x9) = 1;
    At<unsigned char>(self, 0xa) = 1;
    At<unsigned char>(self, 0xb) = 1;
    At<unsigned char>(self, 0xc) = 0;
    At<unsigned char>(self, 0x5) = 0;
    At<unsigned char>(self, 0x4) = 2;
    At<unsigned char>(self, 0x6) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned char>(self, 0xd) = 3;
}
NFS_BIND_CODE(0x00579650, nfs::sweep08::Construct_579650);
NFS_DIAGNOSTIC_CODE(0x00579650, nfs::sweep08::Construct_579650);


// 0x00565B30 and 0x00565B60 -- the same eight-dword zero fill at +0x00, two
// copies of the same generated body (one reloads `this` through an extra
// register, the other does not; neither changes behaviour).
void NFS_THISCALL ZeroFields00_565b30(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
}
NFS_BIND_CODE(0x00565B30, nfs::sweep08::ZeroFields00_565b30);
NFS_DIAGNOSTIC_CODE(0x00565B30, nfs::sweep08::ZeroFields00_565b30);

void NFS_THISCALL ZeroFields00_565b60(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
}
NFS_BIND_CODE(0x00565B60, nfs::sweep08::ZeroFields00_565b60);
NFS_DIAGNOSTIC_CODE(0x00565B60, nfs::sweep08::ZeroFields00_565b60);

// 0x00579630 and 0x00565B80 -- the same seven-dword zero fill at +0x00, two
// copies of the same generated body.
void NFS_THISCALL ZeroFields00x18_579630(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
}
NFS_BIND_CODE(0x00579630, nfs::sweep08::ZeroFields00x18_579630);
NFS_DIAGNOSTIC_CODE(0x00579630, nfs::sweep08::ZeroFields00x18_579630);

void NFS_THISCALL ZeroFields00x18_565b80(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
}
NFS_BIND_CODE(0x00565B80, nfs::sweep08::ZeroFields00x18_565b80);
NFS_DIAGNOSTIC_CODE(0x00565B80, nfs::sweep08::ZeroFields00x18_565b80);
NFS_BIND_CODE(0x004ab190, nfs::sweep08::ZeroFields00x18_565b80);
NFS_DIAGNOSTIC_CODE(0x004ab190, nfs::sweep08::ZeroFields00x18_565b80);

// 0x00565C30 -- a four-dword zero fill at +0x00.
void NFS_THISCALL ZeroFields00x0c_565c30(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
}
NFS_BIND_CODE(0x00565C30, nfs::sweep08::ZeroFields00x0c_565c30);
NFS_DIAGNOSTIC_CODE(0x00565C30, nfs::sweep08::ZeroFields00x0c_565c30);

// 0x00565E80 -- a two-dword zero fill at +0x00.
void NFS_THISCALL ZeroFields00x04_565e80(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
}
NFS_BIND_CODE(0x00565E80, nfs::sweep08::ZeroFields00x04_565e80);
NFS_DIAGNOSTIC_CODE(0x00565E80, nfs::sweep08::ZeroFields00x04_565e80);

// ---------------------------------------------------------------------
// Intrusive-list helpers (find, count, insert)
// ---------------------------------------------------------------------

// 0x00586C10 -- counts the list at +0x08 into +0x18, then counts the list at
// +0x10 into +0x1C; +0x20 starts at 1 and gains one more if the second
// list's first node is not the object cached at +0x28. (Only the first node
// of the second list is ever compared -- a `first` flag guards every
// iteration after it.)
void NFS_THISCALL Scrollerina_CountListIndices(void* self) {
    auto* const scrollerina = static_cast<::nfs::frontend::Scrollerina*>(self);
    At<unsigned>(self, 0x20) = 1;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;

    void* sentinelA = Adjust(static_cast<unsigned char*>(self) + 0x8);
    void* nodeA = Adjust(At<void*>(self, 0x8));
    while (nodeA != sentinelA) {
        ++At<unsigned>(self, 0x18);
        nodeA = Adjust(NextRaw(nodeA));
    }

    void* sentinelB = Adjust(static_cast<unsigned char*>(self) + 0x10);
    void* nodeB = Adjust(scrollerina->field_10);
    bool first = true;
    while (nodeB != sentinelB) {
        ++At<unsigned>(self, 0x1c);
        if (first && nodeB != scrollerina->field_28) {
            ++At<unsigned>(self, 0x20);
        }
        first = false;
        nodeB = Adjust(NextRaw(nodeB));
    }
}
NFS_BIND_CODE(0x00586C10, nfs::sweep08::Scrollerina_CountListIndices);
NFS_DIAGNOSTIC_CODE(0x00586C10, nfs::sweep08::Scrollerina_CountListIndices);

// 0x00586730 -- walks the list at +0x0C to its end without counting or
// mutating anything; the return value is always the fixed sentinel address.
void* NFS_THISCALL WalkToEnd_586730(void* self) {
    void* sentinel = Adjust(static_cast<unsigned char*>(self) + 0xc);
    void* node = Adjust(At<void*>(self, 0xc));
    while (node != sentinel) {
        node = Adjust(NextRaw(node));
    }
    return sentinel;
}
NFS_BIND_CODE(0x00586730, nfs::sweep08::WalkToEnd_586730);
NFS_DIAGNOSTIC_CODE(0x00586730, nfs::sweep08::WalkToEnd_586730);

// 0x005866E0 -- returns the first node in the list at +0x0C whose field at
// +0x8C equals `key`, or null.
void* NFS_THISCALL FindByField8c_5866e0(void* self, unsigned key) {
    void* sentinel = Adjust(static_cast<unsigned char*>(self) + 0xc);
    void* node = Adjust(At<void*>(self, 0xc));
    while (node != sentinel) {
        if (At<unsigned>(node, 0x8c) == key) return node;
        node = Adjust(NextRaw(node));
    }
    return nullptr;
}
NFS_BIND_CODE(0x005866E0, nfs::sweep08::FindByField8c_5866e0);
NFS_DIAGNOSTIC_CODE(0x005866E0, nfs::sweep08::FindByField8c_5866e0);


// 0x00586890 -- true if `target` is non-null and either equals the cached
// field at +0x14 or is the field-+0x0C of some node in the list at +0x0C.
bool NFS_THISCALL Contains_586890(void* self, void* target) {
    if (!target) return false;
    if (target == At<void*>(self, 0x14)) return true;
    void* sentinel = Adjust(static_cast<unsigned char*>(self) + 0xc);
    void* node = Adjust(At<void*>(self, 0xc));
    while (node != sentinel) {
        if (At<void*>(node, 0xc) == target) return true;
        node = Adjust(NextRaw(node));
    }
    return false;
}
NFS_BIND_CODE(0x00586890, nfs::sweep08::Contains_586890);
NFS_DIAGNOSTIC_CODE(0x00586890, nfs::sweep08::Contains_586890);

// 0x00586CF0 -- 1-based index of `target` in the list at +0x08, or 0 if not
// present.
int NFS_THISCALL FindIndexOf_586cf0(void* self, void* target) {
    void* sentinel = Adjust(static_cast<unsigned char*>(self) + 0x8);
    void* node = Adjust(At<void*>(self, 0x8));
    int index = 1;
    while (node != sentinel) {
        if (node == target) return index;
        node = Adjust(NextRaw(node));
        ++index;
    }
    return 0;
}
NFS_BIND_CODE(0x00586CF0, nfs::sweep08::FindIndexOf_586cf0);
NFS_DIAGNOSTIC_CODE(0x00586CF0, nfs::sweep08::FindIndexOf_586cf0);


// 0x00587980 -- 1-based position of `target` in the list at +0x04, minus
// (the object's field at +0xC0, signed-divided by two, rounding toward
// zero); -1 if `target` is null or not present.


// 0x005858F0 -- if `target`'s field at +0x40 holds a node, unlinks it from
// whatever doubly-linked list it currently sits in (prev/next recovered from
// the node's own +0x04/+0x08) and relinks it at the head of `self`'s list at
// +0x04.
void NFS_THISCALL RelinkField40_5858f0(void* self, void* target) {
    unsigned char* node = At<unsigned char*>(target, 0x40);
    if (!node) return;
    unsigned char* a = At<unsigned char*>(node, 4);
    unsigned char* b = node + 4;
    unsigned char* c = At<unsigned char*>(b, 4);
    At<unsigned char*>(c, 0) = a;
    At<unsigned char*>(a, 4) = c;
    unsigned char* d = At<unsigned char*>(self, 4);
    unsigned char* self4 = static_cast<unsigned char*>(self) + 4;
    At<unsigned char*>(self4, 0) = b;
    At<unsigned char*>(d, 4) = b;
    At<unsigned char*>(b, 0) = d;
    At<unsigned char*>(b, 4) = self4;
}
NFS_BIND_CODE(0x005858F0, nfs::sweep08::RelinkField40_5858f0);
NFS_DIAGNOSTIC_CODE(0x005858F0, nfs::sweep08::RelinkField40_5858f0);

// ---------------------------------------------------------------------
// Fixed-table scans (globals, not object fields)
// ---------------------------------------------------------------------

// 0x005720D0 -- scans the four-entry, 12-byte-stride table at 0x8F48B8 for
// an entry whose first dword equals `key`, and returns its address, or null.
void* FindTableEntry_5720d0(unsigned key) {
    return ::nfs::frontend::FindFontStylePreset(key);
}
NFS_BIND_CODE(0x005720D0, nfs::sweep08::FindTableEntry_5720d0);
NFS_DIAGNOSTIC_CODE(0x005720D0, nfs::sweep08::FindTableEntry_5720d0);

// 0x0058AE00 -- fills the 63-entry, 12-byte {tag, 0, 1} table at `self` with
// one entry per tag in 1..0x15 (skipping 0x12 and 0x13), each placed in the
// first slot whose tag is still zero; a tag with no free slot is skipped.
void NFS_THISCALL PopulateAttribTable_58ae00(void* self) {
    for (unsigned tag = 1; tag <= 0x15; ++tag) {
        if (tag == 0x12 || tag == 0x13) continue;
        unsigned slot = 0;
        while (slot < 0x3f && At<unsigned>(self, slot * 0xc) != 0) ++slot;
        if (slot >= 0x3f) continue;
        unsigned char* entry = static_cast<unsigned char*>(self) + slot * 0xc;
        At<unsigned>(entry, 0x0) = tag;
        At<unsigned>(entry, 0x4) = 0;
        At<unsigned>(entry, 0x8) = 1;
    }
}
NFS_BIND_CODE(0x0058AE00, nfs::sweep08::PopulateAttribTable_58ae00);
NFS_DIAGNOSTIC_CODE(0x0058AE00, nfs::sweep08::PopulateAttribTable_58ae00);

// 0x00577740 -- stamps 0xFF into the two marker bytes of all 57 career rows.
void FillMarkerBytes_577740() {
    for (auto& row : frontend::UnlockRows()) {
        row.bytes[1] = 0xff;
        row.bytes[5] = 0xff;
    }
}
NFS_BIND_CODE(0x00577740, nfs::sweep08::FillMarkerBytes_577740);
NFS_DIAGNOSTIC_CODE(0x00577740, nfs::sweep08::FillMarkerBytes_577740);

// ---------------------------------------------------------------------
// Small scalar helpers
// ---------------------------------------------------------------------

// 0x00573C00 -- if `hash` is one of eight fixed literals, clears the flag
// byte at +0x30 and returns either `fallback` (if the flag was already 0) or
// (void*)-1 (if it was set); for any other hash, returns `fallback`
// unconditionally.
void* NFS_THISCALL HashGatedFetch_573c00(void* self, unsigned hash, void* fallback) {
    static const unsigned kHashes[8] = {
        0x9120409eu, 0xb5971bf1u, 0x911c0a4bu, 0x72619778u,
        0x480df13fu, 0xb205316cu, 0x48122792u, 0x4ac5e165u,
    };
    bool matched = false;
    for (unsigned h : kHashes) {
        if (h == hash) { matched = true; break; }
    }
    if (!matched) return fallback;
    void* result = At<unsigned char>(self, 0x30) ? fallback
                                                   : reinterpret_cast<void*>(~0u);
    At<unsigned char>(self, 0x30) = 0;
    return result;
}
NFS_BIND_CODE(0x00573C00, nfs::sweep08::HashGatedFetch_573c00);
NFS_DIAGNOSTIC_CODE(0x00573C00, nfs::sweep08::HashGatedFetch_573c00);

// 0x0059BA40 -- true if `key` equals the field at +0x30 or +0x2C.
bool NFS_THISCALL MatchesEither30Or2c_59ba40(void* self, unsigned key) {
    return key == At<unsigned>(self, 0x30) || key == At<unsigned>(self, 0x2c);
}
NFS_BIND_CODE(0x0059BA40, nfs::sweep08::MatchesEither30Or2c_59ba40);
NFS_DIAGNOSTIC_CODE(0x0059BA40, nfs::sweep08::MatchesEither30Or2c_59ba40);

// 0x0059BA60 -- the adjusted first node of the list at +0x2C, or null if the
// list's own head slot is stored raw (0/absent).
void* NFS_THISCALL FirstOfListAt2c_59ba60(void* self) {
    auto* const obj = static_cast<::nfs::frontend::IconScroller*>(self);
    void* raw = At<void*>(obj->field_2c, 0x4);
    return Adjust(raw);
}
NFS_BIND_CODE(0x0059BA60, nfs::sweep08::FirstOfListAt2c_59ba60);
NFS_DIAGNOSTIC_CODE(0x0059BA60, nfs::sweep08::FirstOfListAt2c_59ba60);

// 0x0059EB80 -- if `key` equals the field at +0x30, sets +0x38 to `value`
// when `flag` is non-zero, or to 0 otherwise; if `key` differs, stores it at
// +0x30 and resets +0x38 to 0.
void NFS_THISCALL SetOrMask38_59eb80(void* self, unsigned key, unsigned value, unsigned char flag) {
    if (key == At<unsigned>(self, 0x30)) {
        At<unsigned>(self, 0x38) = flag ? value : 0;
    } else {
        At<unsigned>(self, 0x30) = key;
        At<unsigned>(self, 0x38) = 0;
    }
}
NFS_BIND_CODE(0x0059EB80, nfs::sweep08::SetOrMask38_59eb80);
NFS_DIAGNOSTIC_CODE(0x0059EB80, nfs::sweep08::SetOrMask38_59eb80);

// 0x005705A0 -- true if either +0x14 or +0x18 is non-zero.
bool NFS_THISCALL Has14Or18_5705a0(void* self) {
    return At<unsigned>(self, 0x14) != 0 || At<unsigned>(self, 0x18) != 0;
}
NFS_BIND_CODE(0x005705A0, nfs::sweep08::Has14Or18_5705a0);
NFS_DIAGNOSTIC_CODE(0x005705A0, nfs::sweep08::Has14Or18_5705a0);

// 0x00564AD0 -- true if `obj` is non-null and bit 0 of its field at +0x1C is
// clear.
bool IsValidAndFlagClear_564ad0(const void* obj) {
    if (!obj) return false;
    return (At<unsigned char>(obj, 0x1c) & 1) == 0;
}
NFS_BIND_CODE(0x00564AD0, nfs::sweep08::IsValidAndFlagClear_564ad0);
NFS_DIAGNOSTIC_CODE(0x00564AD0, nfs::sweep08::IsValidAndFlagClear_564ad0);

// 0x00564A00 -- true if ((+0x20 & +0x18) | (+0x24 & +0x1C)) is non-zero.
bool NFS_THISCALL CombinedMaskNonZero_564a00(void* self) {
    unsigned a = At<unsigned>(self, 0x20) & At<unsigned>(self, 0x18);
    unsigned b = At<unsigned>(self, 0x24) & At<unsigned>(self, 0x1c);
    return (a | b) != 0;
}
NFS_BIND_CODE(0x00564A00, nfs::sweep08::CombinedMaskNonZero_564a00);
NFS_DIAGNOSTIC_CODE(0x00564A00, nfs::sweep08::CombinedMaskNonZero_564a00);

// 0x005649B0 -- true if the field at +0x00 is signed-greater-or-equal to
// `*other`.
bool NFS_THISCALL FieldGE_5649b0(void* self, const int* other) {
    return At<int>(self, 0) >= *other;
}
NFS_BIND_CODE(0x005649B0, nfs::sweep08::FieldGE_5649b0);
NFS_DIAGNOSTIC_CODE(0x005649B0, nfs::sweep08::FieldGE_5649b0);

// 0x005649E0 -- sum of four fields.
unsigned NFS_THISCALL SumFields_5649e0(void* self) {
    return At<unsigned>(self, 0x2c) + At<unsigned>(self, 0x30) +
           At<unsigned>(self, 0x28) + At<unsigned>(self, 0x24);
}
NFS_BIND_CODE(0x005649E0, nfs::sweep08::SumFields_5649e0);
NFS_DIAGNOSTIC_CODE(0x005649E0, nfs::sweep08::SumFields_5649e0);

// 0x00564980 -- packs two words at +0x00 and +0x02 into a dword (high:low).
unsigned NFS_THISCALL PackWords_564980(void* self) {
    return (unsigned(At<unsigned short>(self, 2)) << 16) | At<unsigned short>(self, 0);
}
NFS_BIND_CODE(0x00564980, nfs::sweep08::PackWords_564980);
NFS_DIAGNOSTIC_CODE(0x00564980, nfs::sweep08::PackWords_564980);

// 0x00564960 -- true if the string pointer at +0x0C is non-null and its
// first byte is non-zero.
bool NFS_THISCALL HasNonEmptyStringField_564960(void* self) {
    const char* s = At<const char*>(self, 0xc);
    return s && s[0] != 0;
}
NFS_BIND_CODE(0x00564960, nfs::sweep08::HasNonEmptyStringField_564960);
NFS_DIAGNOSTIC_CODE(0x00564960, nfs::sweep08::HasNonEmptyStringField_564960);

// 0x00565C70 -- true if the tag byte at +0x11 is not the sentinel 0xFF.
bool NFS_THISCALL IsSlotValid_565c70(void* self) {
    return At<unsigned char>(self, 0x11) != 0xff;
}
NFS_BIND_CODE(0x00565C70, nfs::sweep08::IsSlotValid_565c70);
NFS_DIAGNOSTIC_CODE(0x00565C70, nfs::sweep08::IsSlotValid_565c70);

// 0x00566130 -- bit 0 of the byte at +0x12E.
bool NFS_THISCALL TestFlag_566130(void* self) {
    return (At<unsigned char>(self, 0x12e) & 1) != 0;
}
NFS_BIND_CODE(0x00566130, nfs::sweep08::TestFlag_566130);
NFS_DIAGNOSTIC_CODE(0x00566130, nfs::sweep08::TestFlag_566130);

// 0x005649A0 -- top three bits of the byte at +0x05.
unsigned NFS_THISCALL ExtractField5High_5649a0(void* self) {
    return At<unsigned char>(self, 5) >> 5;
}
NFS_BIND_CODE(0x005649A0, nfs::sweep08::ExtractField5High_5649a0);
NFS_DIAGNOSTIC_CODE(0x005649A0, nfs::sweep08::ExtractField5High_5649a0);

// 0x00566140 -- true if `value` is the sentinel 0xFFFFFFFF, or if it equals
// the cached field at +0x12C.
bool NFS_THISCALL EqualsCachedOrSentinel_566140(void* self, unsigned value) {
    if (value == 0xffffffffu) return true;
    return At<unsigned>(self, 0x12c) == value;
}
NFS_BIND_CODE(0x00566140, nfs::sweep08::EqualsCachedOrSentinel_566140);
NFS_DIAGNOSTIC_CODE(0x00566140, nfs::sweep08::EqualsCachedOrSentinel_566140);

// 0x0059CDB0 -- stores three constructor arguments at +0x24/+0x28/+0x2C and
// mirrors the first (post-order: b, c, a) into the fixed global at 0x91CEF8.
void NFS_THISCALL SetFields24_59cdb0(void* self, unsigned a, unsigned b, unsigned c) {
    At<unsigned>(self, 0x24) = b;
    At<unsigned>(self, 0x28) = c;
    At<unsigned>(self, 0x2c) = a;
    using VolumeWord = unsigned __attribute__((may_alias));
    *reinterpret_cast<VolumeWord*>(&::nfs::audio::FrontendMasterVolumeInput()) = b;
}
NFS_BIND_CODE(0x0059CDB0, nfs::sweep08::SetFields24_59cdb0);
NFS_DIAGNOSTIC_CODE(0x0059CDB0, nfs::sweep08::SetFields24_59cdb0);

// 0x005783B0 -- packs three dword arguments, the dword pointed to by a
// fourth, and a byte flag into a fixed six-field record, clearing a
// trailing byte.
void NFS_THISCALL PackFields_5783b0(void* self, unsigned a, unsigned b, unsigned c,
                                     const unsigned* d, unsigned char e) {
    At<unsigned>(self, 0x0) = a;
    At<unsigned>(self, 0x4) = b;
    At<unsigned>(self, 0x8) = c;
    At<unsigned>(self, 0xc) = *d;
    At<unsigned char>(self, 0x10) = e;
    At<unsigned char>(self, 0x11) = 0;
}
NFS_BIND_CODE(0x005783B0, nfs::sweep08::PackFields_5783b0);
NFS_DIAGNOSTIC_CODE(0x005783B0, nfs::sweep08::PackFields_5783b0);

// 0x00564E10 -- copies three fields (+0x1C of a nested object reached via
// +0x08, then the first three dwords past +0x10 of that same object) into
// `dest`, and always returns true.
bool NFS_THISCALL CopyTriple_564e10(void* self, void* dest) {
    unsigned char* src = At<unsigned char*>(self, 8);
    At<unsigned>(dest, 0xc) = At<unsigned>(src, 0x1c);
    src += 0x10;
    At<unsigned>(dest, 0x0) = At<unsigned>(src, 0x0);
    At<unsigned>(dest, 0x4) = At<unsigned>(src, 0x4);
    At<unsigned>(dest, 0x8) = At<unsigned>(src, 0x8);
    return true;
}
NFS_BIND_CODE(0x00564E10, nfs::sweep08::CopyTriple_564e10);
NFS_DIAGNOSTIC_CODE(0x00564E10, nfs::sweep08::CopyTriple_564e10);

// 0x005648B0 -- linear search for `key` in a `count`-word array; returns the
// index or -1.
int FindWordIndex_5648b0(const unsigned short* arr, int count, unsigned short key) {
    for (int i = 0; i < count; ++i) {
        if (arr[i] == key) return i;
    }
    return -1;
}
NFS_BIND_CODE(0x005648B0, nfs::sweep08::FindWordIndex_5648b0);
NFS_DIAGNOSTIC_CODE(0x005648B0, nfs::sweep08::FindWordIndex_5648b0);

// 0x00565BD0 -- stores `value` into a seven-float-stride array at +0x138,
// row `a`, column `b`.
void NFS_THISCALL StoreFloatAt_565bd0(void* self, int a, int b, float value) {
    int idx = a + b * 7;
    At<float>(self, 0x138 + idx * 4) = value;
}
NFS_BIND_CODE(0x00565BD0, nfs::sweep08::StoreFloatAt_565bd0);
NFS_DIAGNOSTIC_CODE(0x00565BD0, nfs::sweep08::StoreFloatAt_565bd0);

// 0x00565C10 -- address of the 0x1C-byte-stride array element `idx` at
// +0x138.
void* NFS_THISCALL AddrIdx1c_565c10(void* self, int idx) {
    return static_cast<unsigned char*>(self) + idx * 0x1c + 0x138;
}
NFS_BIND_CODE(0x00565C10, nfs::sweep08::AddrIdx1c_565c10);
NFS_DIAGNOSTIC_CODE(0x00565C10, nfs::sweep08::AddrIdx1c_565c10);

// 0x00565BF0 -- the same array-element address, but the index is the
// object's own cached field at +0x18C.
void* NFS_THISCALL AddrField18c_565bf0(void* self) {
    unsigned idx = static_cast<::nfs::frontend::FECustomizationRecord*>(self)->field_18c;
    return static_cast<unsigned char*>(self) + idx * 0x1c + 0x138;
}
NFS_BIND_CODE(0x00565BF0, nfs::sweep08::AddrField18c_565bf0);
NFS_DIAGNOSTIC_CODE(0x00565BF0, nfs::sweep08::AddrField18c_565bf0);

// 0x0056FD60 -- index into a 0xB0-byte-stride array starting at self+0x10;
// only the low word of the index is read.
void* NFS_THISCALL IndexInto0xb0Array_56fd60(void* self, unsigned index) {
    return static_cast<unsigned char*>(self) + static_cast<unsigned short>(index) * 0xb0 + 0x10;
}
NFS_BIND_CODE(0x0056FD60, nfs::sweep08::IndexInto0xb0Array_56fd60);
NFS_DIAGNOSTIC_CODE(0x0056FD60, nfs::sweep08::IndexInto0xb0Array_56fd60);

// 0x0058B8B0 -- address one element past the start of a dword array (base
// pointer at +0x04, element count at +0x0C), i.e. the address of the last
// element.
void* NFS_THISCALL LastElementAddr_58b8b0(void* self) {
    unsigned count = At<unsigned>(self, 0xc);
    unsigned char* base = At<unsigned char*>(self, 4);
    return base + count * 4 - 4;
}
NFS_BIND_CODE(0x0058B8B0, nfs::sweep08::LastElementAddr_58b8b0);
NFS_DIAGNOSTIC_CODE(0x0058B8B0, nfs::sweep08::LastElementAddr_58b8b0);

// 0x005721C0, 0x00572170 -- skip past a run of embedded 0x0024-terminated
// word records starting at `*str` (each record is itself word-terminated by
// 0 or by another 0x0024); the first returns the address just past the run,
// the second returns whether the run was non-empty.
// The 0x24-terminated run: after the leading 0x24, word[1] is checked
// against 0x24 and 0 without being counted; if it is 0x24 the address of
// that same word is returned unchanged, if it is 0 the address one past it
// is returned. Otherwise the scan continues one word at a time, and every
// exit past the first word (whether by 0x24 or by 0) returns the address
// one past the word that stopped it -- an asymmetry the original keeps, not
// a simplification.
void* SkipRecordRun_5721c0(const unsigned short* str, unsigned flags) {
    if (!str) return nullptr;
    if (flags & 0x820) return const_cast<unsigned short*>(str);
    if (*str != 0x24) return const_cast<unsigned short*>(str);
    const unsigned short* p = str + 1;
    unsigned short w = *p;
    if (w == 0x24) return const_cast<unsigned short*>(p);
    if (w == 0) return const_cast<unsigned short*>(p + 1);
    for (;;) {
        if (w == 0x24) return const_cast<unsigned short*>(p + 1);
        w = *(p + 1);
        p = p + 1;
        if (w == 0) return const_cast<unsigned short*>(p + 1);
    }
}
NFS_BIND_CODE(0x005721C0, nfs::sweep08::SkipRecordRun_5721c0);
NFS_DIAGNOSTIC_CODE(0x005721C0, nfs::sweep08::SkipRecordRun_5721c0);

// True iff word[1] (right after the leading 0x24) is itself neither 0 nor
// 0x24; the original's tally of how many words follow only ever gets
// compared against zero, so all that matters is whether the scan enters its
// loop body at all. The loop still stops at the same two conditions the
// original does, so it never reads past where the original would.
bool HasRecordRun_572170(const unsigned short* str, unsigned flags) {
    if (!str) return false;
    if (flags & 0x820) return false;
    if (*str != 0x24) return false;
    ++str;
    unsigned short w = *str;
    if (w == 0 || w == 0x24) return false;
    do {
        ++str;
        w = *str;
    } while (w != 0 && w != 0x24);
    return true;
}
NFS_BIND_CODE(0x00572170, nfs::sweep08::HasRecordRun_572170);
NFS_DIAGNOSTIC_CODE(0x00572170, nfs::sweep08::HasRecordRun_572170);

// 0x005722C0 -- if the low word is >= 0xFF80 (i.e. one of the small negative
// word values), masks the whole value down to its low byte first; then
// three fixed word-code lookups, falling through with the (possibly masked)
// input value unmodified if none match.
unsigned NFS_STDCALL RemapCode_5722c0(unsigned value) {
    if (static_cast<unsigned short>(value) >= 0xff80u) value &= 0xffu;
    unsigned short low = static_cast<unsigned short>(value);
    if (low == 0x99) return 0x2122u;
    if (low == 0x9c) return 0x153u;
    if (low == 0xa0) return 0x20u;
    return value;
}
NFS_BIND_CODE(0x005722C0, nfs::sweep08::RemapCode_5722c0);
NFS_DIAGNOSTIC_CODE(0x005722C0, nfs::sweep08::RemapCode_5722c0);

// 0x00572100 -- true if the word at `[esp+4]` is 0x0A or 0x5E.
bool IsNewlineOrCaret_572100(unsigned short value) {
    return value == 0xa || value == 0x5e;
}
NFS_BIND_CODE(0x00572100, nfs::sweep08::IsNewlineOrCaret_572100);
NFS_DIAGNOSTIC_CODE(0x00572100, nfs::sweep08::IsNewlineOrCaret_572100);

// ---------------------------------------------------------------------
// Runtime-length copies (need -fno-builtin, see the file-level comment)
// ---------------------------------------------------------------------

// 0x0059C500 -- writes the single dword at `*src` into `count` slots of
// `dest`, returning the address just past the run. `mov edx,[esp+0x14]` sits
// outside the loop and `mov ebx,[edx]` reloads the same address every turn:
// the source never advances, so this is a fill and not a copy. `src` and
// `dest` are the same type, so the reload stands in our code too.
void* NFS_THISCALL CopyDwordsFrom_59c500(void* /*self*/, unsigned* dest, unsigned count, const unsigned* src) {
    unsigned* out = dest;
    for (unsigned i = 0; i < count; ++i) {
        *out = *src;
        ++out;
    }
    return dest + count;
}
NFS_BIND_CODE(0x0059C500, nfs::sweep08::CopyDwordsFrom_59c500);
NFS_DIAGNOSTIC_CODE(0x0059C500, nfs::sweep08::CopyDwordsFrom_59c500);

// 0x00579300 -- the same fill as 0x0059C500 without the answer: `edx` holds
// the source for the whole loop and is never stepped.
void CopyDwordsFrom_579300(unsigned* dest, unsigned count, const unsigned* src) {
    for (unsigned i = 0; i < count; ++i) {
        dest[i] = *src;
    }
}
NFS_BIND_CODE(0x00579300, nfs::sweep08::CopyDwordsFrom_579300);
NFS_DIAGNOSTIC_CODE(0x00579300, nfs::sweep08::CopyDwordsFrom_579300);

// 0x0058ADD0 -- zeroes a 189-dword (63 x 3) array at `self`+0x08, then tail
// calls into the already-replaced 0x00576BD0, which zeroes the nineteen
// words right after it.
void NFS_THISCALL ZeroBigArrayThenClearRun_58add0(void* self) {
    unsigned char* p = static_cast<unsigned char*>(self) + 8;
    for (int i = 0; i < 0x3f; ++i) {
        At<unsigned>(p, -8) = 0;
        At<unsigned>(p, -4) = 0;
        At<unsigned>(p, 0) = 0;
        p += 0xc;
    }
    nfs::straight::ClearRun_576bd0(self);
}
NFS_BIND_CODE(0x0058ADD0, nfs::sweep08::ZeroBigArrayThenClearRun_58add0);
NFS_DIAGNOSTIC_CODE(0x0058ADD0, nfs::sweep08::ZeroBigArrayThenClearRun_58add0);

// ---------------------------------------------------------------------
// vtable-slot setters (same "index * stride" addressing family)
// ---------------------------------------------------------------------





namespace {

// ---------------------------------------------------------------------
// The per-mode "slot registry" pair, plus the tag-keyed jump-table family
// ---------------------------------------------------------------------

// ds:0x91CF90 is an array of per-mode block pointers; `index` (0 or 1)
// selects one, +0x10 inside it is a pointer, and +0x414 past that lands on
// the fixed-size registry both 0x005806E0 and 0x00580A40 index into.
unsigned char* ModeRegistry(int index) {
    if (index < 0 || index >= 2) return nullptr;
    unsigned char* table = *reinterpret_cast<unsigned char**>(NFS_AT_INT(bss_0091CF90));
    unsigned char* block = At<unsigned char*>(table, index * 4 + 0x10);
    return block + 0x414;
}

}  // namespace

// 0x005806E0 -- for each of 200 twenty-byte slots at the mode registry
// (tag byte at slot+0x11), looks up a fixed 0x38-byte-stride attribute
// entry at registry+0x8728+tag*0x38 (tags over 0x19 have none) and, if that
// entry's first byte marks it valid (not 0xFF), stores `value` at
// entry+0x0C.
void StampEntriesByTag_5806e0(int index, unsigned value) {
    unsigned char* registry = ModeRegistry(index);
    if (!registry) return;
    for (unsigned slotIdx = 0; slotIdx < 200; ++slotIdx) {
        unsigned char* slot = registry + slotIdx * 0x14;
        unsigned char tag = At<unsigned char>(slot, 0x11);
        if (tag > 0x19) continue;
        unsigned char* entry = registry + 0x8728 + tag * 0x38;
        if (At<unsigned char>(entry, 0) == 0xff) continue;
        At<unsigned>(entry, 0xc) = value;
    }
}
NFS_BIND_CODE(0x005806E0, nfs::sweep08::StampEntriesByTag_5806e0);
NFS_DIAGNOSTIC_CODE(0x005806E0, nfs::sweep08::StampEntriesByTag_5806e0);
namespace {

// Advances one attribute entry's small state machine, exactly as the loop
// body in 0x00580A40 does for every matching slot.
void AdvanceEntryState(unsigned char* entry) {
    unsigned char state = At<unsigned char>(entry, 4);
    if (state == 0) {
        unsigned char counter = At<unsigned char>(entry, 6) + 1;
        At<unsigned char>(entry, 6) = counter;
        if (counter > 2) {
            At<signed char>(entry, 3) = At<signed char>(entry, 3) - 1;
            At<unsigned char>(entry, 6) = 0;
        }
        if (At<signed char>(entry, 3) < 0) At<signed char>(entry, 3) = 0;
    } else {
        unsigned char level = At<unsigned char>(entry, 5);
        if (level != 0) At<unsigned char>(entry, 5) = level - 1;
        if (At<unsigned char>(entry, 5) == 0 && state != 4) {
            At<unsigned char>(entry, 4) = 4;
        }
    }
}

}  // namespace

// 0x00580A40 -- for each of 200 twenty-byte slots at the mode registry, if
// the tag byte at slot+0x11 selects a valid attribute entry (same lookup as
// 0x005806E0), advances that entry's state machine.
void AdjustStableImpound_EvadePursuit(int index) {
    unsigned char* registry = ModeRegistry(index);
    if (!registry) return;
    for (unsigned slotIdx = 0; slotIdx < 200; ++slotIdx) {
        unsigned char* slot = registry + slotIdx * 0x14;
        unsigned char tag = At<unsigned char>(slot, 0x11);
        if (tag > 0x19) continue;
        unsigned char* entry = registry + 0x8728 + tag * 0x38;
        if (At<unsigned char>(entry, 0) == 0xff) continue;
        AdvanceEntryState(entry);
    }
}
NFS_BIND_CODE(0x00580A40, nfs::sweep08::AdjustStableImpound_EvadePursuit);
NFS_DIAGNOSTIC_CODE(0x00580A40, nfs::sweep08::AdjustStableImpound_EvadePursuit);
namespace {

// Counts entries in the 63-record, 12-byte-stride {tag, value, flag} table
// at `self` whose tag matches, whose flag is 1, and whose value passes the
// test the caller asks for. The two tests are not the same one: the seven
// fixed-tag cases demand a zero *field* (`mov edi,[ecx-4]; test edi,edi;
// jne skip`), while case 0x4D demands the field equal the key and lets a
// zero *key* stand for any field (`cmp [ecx-4],edx; je matched; test edx,edx;
// jne skip`). Folding both into one formula loses the second.
int CountTaggedEntries(const void* self, unsigned tag, unsigned matchValue, bool useMatchValue) {
    int count = 0;
    for (unsigned i = 0; i < 63; ++i) {
        const unsigned char* e = static_cast<const unsigned char*>(self) + i * 12;
        if (At<unsigned>(e, 0) != tag) continue;
        const unsigned value = At<unsigned>(e, 4);
        if (useMatchValue) {
            if (value != matchValue && matchValue != 0) continue;
        } else {
            if (value != 0) continue;
        }
        if (At<unsigned>(e, 8) == 1) ++count;
    }
    return count;
}

}  // namespace

// 0x00576F90 -- a 55-way byte-indirected jump table keyed by (item->type -
// 0x17); only eight of those cases are distinct (the rest fall to a
// default that returns 0), and one of the eight -- type 0x4D -- matches by
// a 32-bit value packed from item's first two words instead of by a fixed
// tag. Delegates to CountTaggedEntries above.
int NFS_THISCALL CountMatchingEntries_576f90(void* self, const unsigned char* item) {
    unsigned char type = At<unsigned char>(item, 4);
    switch (type) {
    case 0x17: return CountTaggedEntries(self, 8, 0, false);
    case 0x2c: return CountTaggedEntries(self, 0xa, 0, false);
    case 0x3e: return CountTaggedEntries(self, 0xc, 0, false);
    case 0x3f: return CountTaggedEntries(self, 9, 0, false);
    case 0x42: return CountTaggedEntries(self, 0xb, 0, false);
    case 0x43: return CountTaggedEntries(self, 0xb, 0, false);
    case 0x4c: return CountTaggedEntries(self, 0x10, 0, false);
    case 0x4d: {
        unsigned w0 = At<unsigned short>(item, 0);
        unsigned w1 = At<unsigned short>(item, 2);
        unsigned packed = (w1 << 16) | w0;
        return CountTaggedEntries(self, 0xe, packed, true);
    }
    default:
        return 0;
    }
}
NFS_BIND_CODE(0x00576F90, nfs::sweep08::CountMatchingEntries_576f90);
NFS_DIAGNOSTIC_CODE(0x00576F90, nfs::sweep08::CountMatchingEntries_576f90);

}  // namespace nfs::sweep08
