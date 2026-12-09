#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/career/unlock_records.h"
#include "game/frontend/flow/availability_override.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/race/parameters/race_parameters.h"
#include "game/frontend/widescreen.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/widgets/iconscroller.h"
#include "game/frontend/legacy/iconpanel.h"
#include "game/frontend/widgets/scrollerslot.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned char CompareRecordByte_58a5f0([[maybe_unused]] unsigned unused, unsigned identifier);
unsigned char JudgeKeyedRecord_58a0d0(unsigned unused, unsigned identifier, int which);
void* LookupFEPartInfo(unsigned code, int level);
}  // namespace nfs::attrib
namespace nfs::frontend {
void NFS_THISCALL Select_5929d0(void* self, void* slot);
void NFS_THISCALL UpdateScrollArrows_589870(void* self, int position, int span, int steps, int index);
}  // namespace nfs::frontend


namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory

namespace nfs::str {

unsigned Hash(const char* text);
unsigned HashFormatted(const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
int Format(char* destination, const char* format, ...);

}  // namespace nfs::str


namespace nfs::frontend {

void SelectEntryByKey(void* self, const void* key, char alsoClear);
void ClearSubtree(void* node);
void MarkSubtree(void* node);
unsigned NFS_THISCALL IndexOf_586ca0(void* self, const void* wanted);
unsigned CodeFor_5768a0(int code);
unsigned MapCode_5769c0(unsigned code);

}  // namespace nfs::frontend

namespace nfs::frontend {

void SetFlagById_515f20(void* key, unsigned id, unsigned char enable);
unsigned char Known_576ad0(unsigned key);
void* NFS_THISCALL FindGlyph_569bf0(void* self, unsigned code);

}  // namespace nfs::frontend

namespace nfs::egami {

int NFS_THISCALL Lookup_7e89d0(void* self, const void* key, unsigned code);

}  // namespace nfs::egami


namespace nfs::stl {

void* NFS_THISCALL ListLinkTail(void* self, unsigned value);

}  // namespace nfs::stl

namespace nfs::sweep22 {
long double NFS_THISCALL MeasureRun_586130(void*,const unsigned short*,unsigned,unsigned,unsigned char);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The list idiom of the original: a link pointer of zero means "no node", and
// a node's base sits four bytes below its link.
unsigned char* Step(void* link) {
    return link != nullptr ? static_cast<unsigned char*>(link) - 4 : nullptr;
}

unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The four bytes the instruction stream carries, read as the number they are.
float AsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

// Nothing at 0x00890968 but a float zero; the original loads it rather than
// clearing a register because the answer leaves on the coprocessor stack.
constexpr unsigned kFloatZero = 0x00000000u;

using VirtualVoid = void NFS_THISCALL(void*);
using VirtualDelete = void NFS_THISCALL(void*, int);
using VirtualTakes = void NFS_THISCALL(void*, void*);
using VirtualAsks = int NFS_THISCALL(void*, void*);
using VirtualCounts = int NFS_THISCALL(void*, void*);

// Slot N of the object's own table.
template <class Fn>
Fn* Slot(void* object, unsigned index) {
    return reinterpret_cast<Fn*>(
        (*reinterpret_cast<void***>(object))[index]);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00580F40. Two hundred fixed-size slots at the object's base, and for each
// live one a callback on the visitor handed in. A slot counts when its first
// word is not -1, when the flags at +0x0C carry both a high and a low half of
// the mask 0x000F0002, and when the small index at +0x11 is 0x19 or less; the
// row the index picks, 0x38 bytes wide, starts at the object's +0x8728 and is
// skipped when its first byte is 0xFF. The answers are added up.
//
// The `setge/dec/and` before the read is the original's way of writing
// `index < 0xC8 ? cursor : nullptr`; inside the loop the bound already holds,
// so the mask never fires.
int NFS_THISCALL FEPlayerCarDB_ForAllCareerRecordsSum(void* self, void* visitor) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    int total = 0;
    unsigned char* cursor = base;
    for (int index = 0; index < 0xc8; ++index, cursor += 0x14) {
        unsigned char* const slot = (index < 0xc8) ? cursor : nullptr;
        if (*reinterpret_cast<int*>(slot) == -1) {
            continue;
        }
        const unsigned flags = At<unsigned>(slot, 0xc) & 0x000f0002u;
        if ((flags & 0xffff0000u) == 0u) {
            continue;
        }
        if ((flags & 0x0000ffffu) == 0u) {
            continue;
        }
        const unsigned char kind = At<unsigned char>(slot, 0x11);
        if (kind > 0x19u) {
            continue;
        }
        unsigned char* const row = base + kind * 0x38u + 0x8728u;
        if (*row == 0xffu) {
            continue;
        }
        if (row == nullptr) {
            continue;
        }
        total += Slot<VirtualCounts>(visitor, 1)(visitor, row);
    }
    return total;
}


// ---------------------------------------------------------------------------
// 0x00586210. The widest of the runs the text ends in: the whole string first,
// then every suffix. Line feed and the caret are skipped as starting points
// unless bit 5 of the flags is set. Ties keep the earlier run.
float NFS_THISCALL WidestSuffix_586210(void* self, const unsigned short* text,
                                       unsigned flags) {
    float best = MeasureRun_586130(self, text, 0u, 0u, 0u);
    const unsigned short* cursor = text;
    unsigned short ch = *cursor++;
    if (ch != 0u) {
        const unsigned mask = flags & 0x20u;
        do {
            if (mask != 0u || (ch != 0xau && ch != 0x5eu)) {
                const float run = MeasureRun_586130(self, cursor, 0u, 0u, 0u);
                if (!(run < best || run == best)) {
                    best = run;
                }
            }
            ch = *cursor++;
        } while (ch != 0u);
    }
    return best;
}

// ---------------------------------------------------------------------------
// 0x005867D0 and 0x00586830. The same walk over the list at +0x0C, clearing or
// marking the subtree each entry keeps at +0x0C, and then the one at +0x14 of
// the object itself. An empty list skips the second one too.
void NFS_THISCALL ScrollerSlot_Show(void* self) {
    auto* const slot = static_cast<::nfs::frontend::ScrollerSlot*>(self);
    unsigned char* const link =
        reinterpret_cast<unsigned char*>(&slot->field_c);
    void* const head = slot->field_c;
    if (head == link) {
        return;
    }
    unsigned char* node = Step(head);
    while (node != Step(link)) {
        frontend::ClearSubtree(At<void*>(node, 0xc));
        node = Step(At<void*>(node, 0x4));
    }
    frontend::ClearSubtree(slot->field_14);
}

void NFS_THISCALL MarkSubtrees_586830(void* self) {
    auto* const slot = static_cast<::nfs::frontend::ScrollerSlot*>(self);
    unsigned char* const link =
        reinterpret_cast<unsigned char*>(&slot->field_c);
    void* const head = slot->field_c;
    if (head == link) {
        return;
    }
    unsigned char* node = Step(head);
    while (node != Step(link)) {
        frontend::MarkSubtree(At<void*>(node, 0xc));
        node = Step(At<void*>(node, 0x4));
    }
    frontend::MarkSubtree(slot->field_14);
}

// ---------------------------------------------------------------------------
// 0x00586B80. Two lists walked in step: while both the one at +0x08 and the
// one at +0x10 still have entries, the entries of the first have their
// subtrees cleared; whatever is left of the first list afterwards is marked.
// The cursor of the first list carries over from one loop into the other.
void NFS_THISCALL ClearThenMark_586b80(void* self) {
    unsigned char* const first = Field(self, 0x8);
    unsigned char* const second = Field(self, 0x10);
    unsigned char* left = Step(*reinterpret_cast<void**>(first));
    unsigned char* right = Step(*reinterpret_cast<void**>(second));

    while (right != Step(second) && left != Step(first)) {
        ScrollerSlot_Show(left);
        void* const next = At<void*>(left, 0x4);
        right = Step(At<void*>(right, 0x4));
        left = Step(next);
    }

    while (left != Step(first)) {
        MarkSubtrees_586830(left);
        left = Step(At<void*>(left, 0x4));
    }
}

// ---------------------------------------------------------------------------
// 0x00586D40. The ring at +0x10 is emptied: each entry is unlinked by hand and
// deleted through its own table, and three fields of the object go back to
// zero afterwards.
void NFS_THISCALL DropRing_586d40(void* self) {
    static_cast<frontend::SliderRowList*>(self)->DropData();
}

// ---------------------------------------------------------------------------


// ---------------------------------------------------------------------------
// 0x005878C0. Make one entry current. Its index, as the object's own table
// reports it, has to be inside the count at +0x24; every entry of the list at
// +0x04 has its flag cleared first, and the new one is refused if its byte at
// +0x20 is set. The index the table reports the second time is kept at +0xC8.


// ---------------------------------------------------------------------------
// 0x00588350. One frame of an animated page. Two numbers are asked for and
// stored in the frame record, four fields are copied across, the record is
// linked onto the ring at +0x2C, and the clock at +0xD8 advances by the step
// at +0xE0 plus the offset at +0x100. Then four of the record's own methods
// run, the two magnitudes go in at +0x14 and +0x18, and the frame number the
// counter held before the step is the answer.
//
// 0x00573CC0 is a thiscall: `mov esi,ecx` at 0x00573CCD, and it reads
// [esi+0x104] and [esi+0x10] out of that object. The original reaches it with
// ecx still holding its own `this` (0x0058835B calls it with esi = ecx
// untouched since 0x00588351), so the object is this page, not the stack
// argument.
int NFS_THISCALL PushFrame_588350(void* self, void* frame) {
    At<int>(frame, 0x2c) = ::nfs::CodeAt<int NFS_THISCALL(void*, void*)>(0x00573cc0u)(self, At<void*>(self, 0xb0));
    At<int>(frame, 0x24) = ::nfs::CodeAt<int NFS_THISCALL(void*, void*)>(0x00573d80u)(self, At<void*>(self, 0xbc));
    At<unsigned>(frame, 0xc) = At<unsigned>(self, 0xd4);
    At<unsigned>(frame, 0x10) = At<unsigned>(self, 0xd8);
    At<unsigned>(frame, 0x30) = At<unsigned>(self, 0xe4);
    At<unsigned>(frame, 0x34) = At<unsigned>(self, 0xe8);

    void* const tail = At<void*>(self, 0x30);
    unsigned char* const ring = Field(self, 0x2c);
    unsigned char* const node = Field(frame, 0x4);
    At<void*>(tail, 0x0) = node;
    At<void*>(ring, 0x4) = node;
    At<void*>(node, 0x0) = ring;
    At<void*>(node, 0x4) = tail;

    const float advanced = At<float>(self, 0x100) + At<float>(self, 0xe0);
    ++At<int>(self, 0x104);
    const float clock = advanced + At<float>(self, 0xd8);
    At<float>(self, 0xd8) = clock;
    At<float>(self, 0xf8) = clock;

    if (At<unsigned char>(frame, 0x28) == 0u) {
        Slot<VirtualVoid>(frame, 8)(frame);
    }
    Slot<VirtualVoid>(frame, 5)(frame);
    Slot<VirtualVoid>(frame, 3)(frame);
    Slot<VirtualVoid>(frame, 4)(frame);

    At<float>(frame, 0x14) = __builtin_fabsf(At<float>(self, 0xdc));
    At<float>(frame, 0x18) = __builtin_fabsf(At<float>(self, 0xe0));
    return At<int>(self, 0x104) - 1;
}


// ---------------------------------------------------------------------------
// 0x00589D60. The three bytes at 0x0091D3D0 are cleared and the pair
// (0x008F5108, 0x0091D3D4) records what to go back to. A non-null first
// argument also opens "CustomizeMain.fng" before the pair is written.
void RememberReturn_589d60(void* screen, unsigned token) {
    NFS_OBJ(bss_0091D3D0) = 0u;
    NFS_OBJ(bss_0091D3D1) = 0u;
    Global<unsigned char>(NFS_AT(bss_0091D3D2)) = 0u;

    if (screen != nullptr) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*, const char*, int, int, int)>(NFS_OBJ(publishedFrontendController),
                        reinterpret_cast<const char*>(NFS_AT(rdata_0089FAC0)), 0, 0, 0);
    }
    Global<void*>(NFS_AT(data_008F5108)) = screen;
    NFS_OBJ(bss_0091D3D4) = token;
}


// ---------------------------------------------------------------------------
namespace {

// ---------------------------------------------------------------------------
// 0x0058A020 and 0x0058A4A0, the same body twice; 0x0058A080 and 0x0058A500,
// likewise. They belong to the family already in frontend/screenfields.cpp:
// a row of the table at 0x0091CD14, one entry per eight bytes, holds the level
// a row needs, and the answer is "yes" when the level asked about is no
// higher -- or when the object says so at +0xAC bit 14 or +0x90DC, or when the
// global at 0x00926124 is set. The first pair reads the level out of the fifth
// byte of the record handed in and also answers yes for level zero; the second
// pair is given the level as a number.

void* Owner() {
    return At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
}

}  // namespace

unsigned char CheckGivenLevel_58a080(unsigned, unsigned key, int level) {
    void* const owner = Owner();
    const int limit = static_cast<signed char>(
        frontend::UnlockRows()[frontend::MapCode_5769c0(key)].bytes[4]);

    unsigned char answer = (level <= limit) ? 1u : 0u;
    answer |= static_cast<unsigned char>((At<unsigned>(owner, 0xac) >> 14) &
                                         1u);
    answer |= At<unsigned char>(owner, 0x90dc);
    answer |= ::nfs::frontend::ContentAvailabilityOverride::Byte();
    return answer;
}

unsigned char AnyGivenCheck_58a960(unsigned mask, unsigned key, int level,
                                   unsigned fourth, unsigned fifth) {
    if (::nfs::frontend::ContentAvailabilityOverride::Byte() != 0u) {
        return 1u;
    }
    unsigned char answer = 0u;
    if ((mask & 1u) != 0u) {
        answer = CheckGivenLevel_58a080(mask, key, level);
        static_cast<void>(fourth);
    }
    if ((mask & 2u) != 0u) {
        answer |= ::nfs::CodeAt<unsigned char(unsigned, unsigned, int, unsigned)>(0x0058a5c0u)(mask, key, level, fifth);
    }
    if ((mask & 4u) != 0u) {
        answer |= CheckGivenLevel_58a080(mask, key, level);
    }
    return answer;
}

unsigned char AnyKeyCheck_58a9f0(unsigned mask, unsigned key, unsigned third) {
    if (::nfs::frontend::ContentAvailabilityOverride::Byte() != 0u) {
        return 1u;
    }
    unsigned char answer = 0u;
    if ((mask & 1u) != 0u) {
        answer = ::nfs::Named<decltype(::nfs::attrib::JudgeKeyedRecord_58a0d0)>(
            &::nfs::attrib::JudgeKeyedRecord_58a0d0)(mask, key, __builtin_bit_cast(int, third));
    }
    if ((mask & 2u) != 0u) {
        answer |= ::nfs::Named<unsigned char(unsigned, unsigned)>(&::nfs::attrib::CompareRecordByte_58a5f0)(
            mask, key);
    }
    if ((mask & 4u) != 0u) {
        answer |= ::nfs::Named<decltype(::nfs::attrib::JudgeKeyedRecord_58a0d0)>(
            &::nfs::attrib::JudgeKeyedRecord_58a0d0)(mask, key, 0);
    }

    if (Global<unsigned char>(NFS_AT(data_008F8718)) != 0u) {
        if (frontend::Known_576ad0(key) != 0u) {
            return static_cast<unsigned char>(1u | answer);
        }
    }
    return static_cast<unsigned char>(0u | answer);
}

// ---------------------------------------------------------------------------
// 0x0058ACD0, 0x0058AD10 and 0x0058AD60. One number out of the row 0x0058AAB0
// finds, truncated towards zero -- the original leaves through the compiler's
// own `_ftol` at 0x007C4B80, which is why the answer is a 64-bit integer. A
// row that is not there answers zero. The first is keyed by a code the game
// maps, the other two by a code and the level in the record's fifth byte; the
// last one reads +0x04 of the row where the middle one reads +0x08.
long long RowValueByKey_58acd0(int, unsigned key, int level) {
    unsigned bits = 0u;
    const unsigned code = frontend::MapCode_5769c0(key);
    if (code != 0u) {
        void* const row =
            ::nfs::Named<void*(unsigned, int)>(&::nfs::attrib::LookupFEPartInfo)(code, level);
        if (row != nullptr) {
            bits = At<unsigned>(row, 0x8);
        }
    }
    return static_cast<long long>(AsFloat(bits));
}

long long RowValueByRecord_58ad10(int, unsigned key, void* record) {
    unsigned bits = 0u;
    const unsigned code = frontend::CodeFor_5768a0(static_cast<int>(key));
    if (code != 0u) {
        const signed char level = static_cast<signed char>(
            static_cast<unsigned char>(At<unsigned char>(record, 0x5) >> 5));
        void* const row =
            ::nfs::Named<void*(unsigned, int)>(&::nfs::attrib::LookupFEPartInfo)(code, level);
        if (row != nullptr) {
            bits = At<unsigned>(row, 0x8);
        }
    }
    return static_cast<long long>(AsFloat(bits));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ListLinkTailFn = decltype(::nfs::stl::ListLinkTail);

// ---------------------------------------------------------------------------
// 0x0058BBD0. The record 0x00524880 finds for a key, with its children
// followed: a child of kind 5 is a key of its own and is looked up the same
// way, everything else is appended to the list at +0x08. The record found for
// the outer key is the answer whatever the children turn out to be.
void* NFS_THISCALL ExpandRecord_58bbd0(void* self, unsigned key) {
    void* const record =
        ::nfs::frontend::FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)), key, ::nfs::frontend::FEObjectKind::Group);
    if (record == nullptr) {
        return record;
    }

    void* child = At<void*>(record, 0x64);
    while (child != nullptr) {
        if (At<int>(child, 0x18) == 5) {
            ExpandRecord_58bbd0(self, At<unsigned>(child, 0x10));
        } else {
            ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(Field(self, 0x8),
                                      reinterpret_cast<unsigned>(child));
        }
        child = At<void*>(child, 0x4);
    }
    return record;
}

// ---------------------------------------------------------------------------
// 0x005926B0. The page is laid out again: an optional virtual call first, and
// then, when +0xA0 says the list has a scroll bar, the bar at +0x34 is given
// the window (+0x18, +0x1C, +0x20) and the index of the entry at +0x24.
void NFS_THISCALL Relayout_5926b0(void* self, unsigned char full) {
    static_cast<frontend::SliderRowList*>(self)->RefreshLayout(full);
}

// ---------------------------------------------------------------------------
// 0x0059B790. The n-th entry of the list at +0x08, counting from one, is
// activated. A list shorter than that answers no.
//
// 0x005929D0 is a thiscall -- `mov esi,ecx` at 0x005929D8, and everything it
// writes goes to [esi+0x24], [esi+0x2C], [esi+0xA1] and the object's own
// vtable slot at +0x04. The original of this function keeps its `this` in ecx
// across the whole walk (0x0059B7AD is `lea ecx,[ecx+0x0]`, padding that
// leaves it standing) and hands it over as it is.
bool NFS_THISCALL ActivateNth_59b790(void* self, int wanted) {
    unsigned char* const link = Field(self, 0x8);
    unsigned char* node = Step(*reinterpret_cast<void**>(link));
    int position = 1;
    while (node != Step(link)) {
        if (position == wanted) {
            ::nfs::Named<void NFS_THISCALL(void*, void*)>(&::nfs::frontend::Select_5929d0)(self,
                                                                    node);
            return true;
        }
        node = Step(At<void*>(node, 0x4));
        ++position;
    }
    return false;
}

}  // namespace nfs::sweep22

NFS_BIND_CODE(0x00580f40, nfs::sweep22::FEPlayerCarDB_ForAllCareerRecordsSum);
NFS_DIAGNOSTIC_CODE(0x00580f40, nfs::sweep22::FEPlayerCarDB_ForAllCareerRecordsSum);
NFS_BIND_CODE(0x00586210, nfs::sweep22::WidestSuffix_586210);
NFS_DIAGNOSTIC_CODE(0x00586210, nfs::sweep22::WidestSuffix_586210);
NFS_BIND_CODE(0x005867d0, nfs::sweep22::ScrollerSlot_Show);
NFS_DIAGNOSTIC_CODE(0x005867d0, nfs::sweep22::ScrollerSlot_Show);
NFS_BIND_CODE(0x00586830, nfs::sweep22::MarkSubtrees_586830);
NFS_DIAGNOSTIC_CODE(0x00586830, nfs::sweep22::MarkSubtrees_586830);
NFS_BIND_CODE(0x00586b80, nfs::sweep22::ClearThenMark_586b80);
NFS_DIAGNOSTIC_CODE(0x00586b80, nfs::sweep22::ClearThenMark_586b80);
NFS_BIND_CODE(0x00586d40, nfs::sweep22::DropRing_586d40);
NFS_DIAGNOSTIC_CODE(0x00586d40, nfs::sweep22::DropRing_586d40);
NFS_BIND_CODE(0x00588350, nfs::sweep22::PushFrame_588350);
NFS_DIAGNOSTIC_CODE(0x00588350, nfs::sweep22::PushFrame_588350);
NFS_BIND_CODE(0x00589d60, nfs::sweep22::RememberReturn_589d60);
NFS_DIAGNOSTIC_CODE(0x00589d60, nfs::sweep22::RememberReturn_589d60);
NFS_BIND_CODE(0x0058a080, nfs::sweep22::CheckGivenLevel_58a080);
NFS_DIAGNOSTIC_CODE(0x0058a080, nfs::sweep22::CheckGivenLevel_58a080);
NFS_BIND_CODE(0x0058a500, nfs::sweep22::CheckGivenLevel_58a080);
NFS_DIAGNOSTIC_CODE(0x0058a500, nfs::sweep22::CheckGivenLevel_58a080);
NFS_BIND_CODE(0x0058a960, nfs::sweep22::AnyGivenCheck_58a960);
NFS_DIAGNOSTIC_CODE(0x0058a960, nfs::sweep22::AnyGivenCheck_58a960);
NFS_BIND_CODE(0x0058a9f0, nfs::sweep22::AnyKeyCheck_58a9f0);
NFS_DIAGNOSTIC_CODE(0x0058a9f0, nfs::sweep22::AnyKeyCheck_58a9f0);
NFS_BIND_CODE(0x0058acd0, nfs::sweep22::RowValueByKey_58acd0);
NFS_DIAGNOSTIC_CODE(0x0058acd0, nfs::sweep22::RowValueByKey_58acd0);
NFS_BIND_CODE(0x0058ad10, nfs::sweep22::RowValueByRecord_58ad10);
NFS_DIAGNOSTIC_CODE(0x0058ad10, nfs::sweep22::RowValueByRecord_58ad10);
NFS_BIND_CODE(0x0058bbd0, nfs::sweep22::ExpandRecord_58bbd0);
NFS_DIAGNOSTIC_CODE(0x0058bbd0, nfs::sweep22::ExpandRecord_58bbd0);
NFS_BIND_CODE(0x005926b0, nfs::sweep22::Relayout_5926b0);
NFS_DIAGNOSTIC_CODE(0x005926b0, nfs::sweep22::Relayout_5926b0);
NFS_BIND_CODE(0x0059b790, nfs::sweep22::ActivateNth_59b790);
NFS_DIAGNOSTIC_CODE(0x0059b790, nfs::sweep22::ActivateNth_59b790);
