#include "game/frontend/packages/fepackage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/widgets/fe_group.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/storage/slot_pool_block.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/race/parameters/race_parameters.h"
#include "game/memory/heap/general_heap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/text/textinputtracker.h"
#include "game/frontend/text/text_input_tracker.h"
#include "game/frontend/text/text_input_field.h"
#include "game/frontend/screens/customtuningscreen.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib
namespace nfs::frontend {
bool NFS_THISCALL SetText_5b5bb0(void* self, const char* name);
int NFS_STDCALL ReadEscapedLine_5afe00(short* out, const char* text, unsigned* position, unsigned limit);
unsigned char NFS_THISCALL FormatThenPost_58e520(void* self, unsigned char alternate);
unsigned char NFS_THISCALL Scrollerina_Scroll(void* self, int direction);
unsigned char NFS_THISCALL Scrollerina_ScrollWrapped(void* self, int direction);
void NFS_THISCALL AddToBucket_5b5c30(void* self, void* record);
void NFS_THISCALL PublishRows_582c70(void* self);
void NFS_THISCALL SetText_5b6df0(void* self, const char* name);
void* PayloadOf_5720b0(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep22 {
void* NFS_THISCALL ExpandRecord_58bbd0(void* self, unsigned key);
}  // namespace nfs::sweep22


namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x005A0380, 229 bytes. Turbo dial HUD element constructor, same family:
// mask +0x18 = 0x80020000, listener added with 0x5652E0; +0x30 gets 0x8A02F8
// then 0x8A24C0, base table 0x8A24C8, +0x38 byte set, +0x3C cleared. Then
// +0x40 = 0x58BBD0(self, hash "TURBO_GROUP"), +0x48 = the package's object
// "3rdperson_TurboDial", +0x44 = its object "TURBO_LINES" (FEngFindObject
// 0x524850, the package reread from +0x10 each time). Answers self. The EH
// frame is dropped. Thiscall, three stack words, `ret 0xc`.
void* NFS_THISCALL Construct_5a0380(void* self, void* owner, void* package,
                                   unsigned /*unused*/) {
    using AddFn = void* NFS_THISCALL(void*, unsigned, void*);
    using HashFn = unsigned(const char*);
    using GroupFn = void* NFS_THISCALL(void*, unsigned);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    At<void*>(self, 0x8) = bytes + 0x8;
    At<void*>(self, 0xc) = bytes + 0x8;
    At<void*>(self, 0x10) = package;
    At<unsigned>(self, 0x18) = 0x80020000u;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::CodeAt<AddFn>(0x005d7930u)(owner, CodeAddress(0x005652e0u), bytes + 0x30);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x58);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A24C0, 0x8);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A24C0);
    At<unsigned char>(self, 0x38) = 1;
    At<unsigned>(self, 0x3c) = 0;
    const unsigned group =
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(ImageText(NFS_AT(rdata_008A24D0)));
    At<void*>(self, 0x40) = ::nfs::Named<GroupFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(self, group);
    void* scope = At<void*>(self, 0x10);
    At<void*>(self, 0x48) = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(scope),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(ImageText(NFS_AT(rdata_008A24AC))));
    scope = At<void*>(self, 0x10);
    At<void*>(self, 0x44) = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(scope),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(ImageText(NFS_AT(rdata_008A24A0))));
    return self;
}

// 0x005A3790, 181 bytes. Text entry key handler: refuses (answers 0) unless
// byte +0x410 is set and an input object sits at +0x414. The key counter
// +0x408 is then advanced. Enter (0xD) calls ReturnPressed (0x599100) on the
// input only when the counter was nonzero before; Escape (0x1B) calls
// EscapePressed (0x5991B0); Backspace (8) drops the last UTF-16 unit of the
// buffer at +0x100 (length +0x300) when there is one; any other key is
// accepted by 0x56C820 and appended while the length is below +0x40C
// (signed). All these answer 1. Thiscall, one stack word, `ret 0x4`.
bool NFS_THISCALL __attribute__((noipa, force_align_arg_pointer,
                               optimize("no-optimize-sibling-calls")))
OnKey_5a3790(void* self, int key) {
    return static_cast<TextInputTracker*>(self)->HandleKey(key);
}

// 0x005A3B60, 201 bytes. Shows the selected car in the car viewer: a
// 0x310-byte RideInfo on the frame is initialised (0x739A70 with -1, 0, 0,
// 0) and filled by BuildRideForPlayer (0x5910E0 on [+0x10]+0x414) with the
// car of the current row (+0x18, rows of 0x18 bytes from +0x2C) -- unless
// one of bits 0, 8, 16 of +0x12C is set; then the database 0x91CF90 decides:
// with none of bits 2, 6, 3 of its +0x12C the car comes from its [+0x10]
// +0xA8, otherwise again from the row. Then CarViewer::SetRideInfo
// (0x7A9DB0, cdecl) with 2, 0. Thiscall, bare `ret`.
void NFS_THISCALL ShowRide_5a3b60(void* self) {
    alignas(4) unsigned char ride[0x310];
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
    const unsigned flags = At<unsigned>(self, 0x12c);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    if ((flags & 1u) == 0 && ((flags >> 16) & 1u) == 0 &&
        ((flags >> 8) & 1u) == 0) {
        const unsigned car = At<unsigned>(bytes + At<int>(self, 0x18) * 0x18,
                                          0x2c);
        void* const players =
            static_cast<unsigned char*>(At<void*>(self, 0x10)) + 0x414;
        ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
            reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(players), car,
            0, ride);
    } else {
        void* const players =
            static_cast<unsigned char*>(At<void*>(self, 0x10)) + 0x414;
        void* const database = NFS_OBJ(bss_0091CF90, .field_00);
        const unsigned mode = At<unsigned>(database, 0x12c);
        unsigned car;
        if (((mode >> 2) & 1u) == 0 && ((mode >> 6) & 1u) == 0 &&
            ((mode >> 3) & 1u) == 0) {
            car = At<unsigned>(At<void*>(database, 0x10), 0xa8);
        } else {
            car = At<unsigned>(bytes + At<int>(self, 0x18) * 0x18, 0x2c);
        }
        ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
            reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(players), car,
            0, ride);
    }
    ::nfs::frontend::CarViewer::SetRideInfo(ride, 2, 0);
}

// 0x005A45B0, 188 bytes. Draws one frontend object by its kind: nothing when
// bit 0x40 of +0x1C is set; kind (+0x18) 7 first gets bit 0x2000000 in
// +0x1C. A widget at +0x58 whose +0xC has bit 1 set, on an object without
// bit 0x2000000, is drawn by 0x582C70 alone. Otherwise the jump table at
// 0x5A466C picks by kind: 1 -> 0x59A500, 2 -> 0x5A4390, 7 -> 0x599DB0,
// 9 -> 0x59A790, 12 -> 0x59A060, each thiscall on self with the object, the
// widget and the render info; other kinds draw nothing. Thiscall, two stack
// words, `ret 0x8`.
void NFS_THISCALL Draw_5a45b0(void* self, void* object, void* info) {
    using WidgetFn = void NFS_THISCALL(void*);
    using DrawFn = void NFS_THISCALL(void*, void*, void*, void*);
    const unsigned flags = At<unsigned>(object, 0x1c);
    if ((flags & 0x40u) != 0) {
        return;
    }
    const int kind = At<int>(object, 0x18);
    if (kind == 7) {
        At<unsigned>(object, 0x1c) = flags | 0x2000000u;
    }
    void* const widget = At<void*>(object, 0x58);
    if (widget != nullptr && ((At<unsigned>(widget, 0xc) >> 1) & 1u) != 0 &&
        (At<unsigned>(object, 0x1c) & 0x2000000u) == 0) {
        ::nfs::Named<WidgetFn>(&::nfs::frontend::PublishRows_582c70)(widget);
        return;
    }
    unsigned target;
    switch (kind) {
    case 1:
        target = CodeAddress(0x0059a500u);
        break;
    case 2:
        target = CodeAddress(0x005a4390u);
        break;
    case 7:
        target = CodeAddress(0x00599db0u);
        break;
    case 9:
        target = CodeAddress(0x0059a790u);
        break;
    case 12:
        target = CodeAddress(0x0059a060u);
        break;
    default:
        return;
    }
    CodeAt<DrawFn>(target)(self, object, widget, info);
}

// 0x005A46A0, 110 bytes. Draws a frontend object after publishing its
// depth: the value is +0x24 of the object's +0x2C, plus +0x48 of the entry
// (0xB0 bytes each, from self) named by the word at +0x20 when nonzero,
// kept wide. Hidden objects (bit 0 of +0x1C) stop there. When the wide
// value is not equal to the float at 0x91D90C (`test ah,0x44` + `jnp`,
// unordered stores) it is stored there (fstp) and 0x6CB5D0 is called; then
// 0x5A45B0 draws it with the render info of the package at 0x91CFAC
// (0x5720B0). Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Draw_5a46a0(void* self, void* object) {
    using NothingFn = void();
    using InfoFn = void*(void*);
    using DrawFn = void NFS_THISCALL(void*, void*, void*);
    long double depth = At<float>(At<void*>(object, 0x2c), 0x24);
    const unsigned short entry = At<unsigned short>(object, 0x20);
    if (entry != 0) {
        depth += At<float>(static_cast<unsigned char*>(self) + entry * 0xb0u,
                           0x48);
    }
    if ((At<unsigned char>(object, 0x1c) & 1u) != 0) {
        return;
    }
    if (depth != static_cast<long double>(NFS_OBJ(bss_0091D90C))) {
        NFS_OBJ(bss_0091D90C) = static_cast<float>(depth);
        ::nfs::CodeAt<NothingFn>(0x006cb5d0u)();
    }
    void* const info =
        ::nfs::Named<InfoFn>(&::nfs::frontend::PayloadOf_5720b0)(NFS_OBJ(bss_0091CFAC));
    ::nfs::Named<DrawFn>(&::nfs::frontend::Draw_5a45b0)(self, object, info);
}

// 0x005A5790, 123 bytes. Scrollerina: drops a datum's highlight. Nothing
// happens for a null datum or when either list (+0x8, +0x10) is empty.
// Byte +0x14 of the datum is cleared; its slot is found (0x592490) and,
// when there is one, byte +0x28 of the slot is cleared -- except when the
// datum is the current one (+0x24): then the list is scrolled forward
// (Scroll 0x5A5020 with 1) and the slot keeps its mark if it is the node
// at +0xC less 4 (null node -> null); if that scroll fails, backward with
// -1, and a failed scroll leaves everything, otherwise the mark stays when
// the slot is the node at +0x8 less 4. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Unmark_5a5790(void* self, void* datum) {
    static_cast<SliderRowList*>(self)->DisableDatum(datum);
}


// 0x005A8BA0, 105 bytes. Broadcasts a screen message over the ring at +0x4
// (entries 4 bytes before their link, null link -> null entry): every entry
// whose +0x20 is nonzero and equal to the fourth word and that has a screen
// at +0x1C gets 0x5A4820 (thiscall on that screen) with all four words.
// The walk stops at the ring head less 4. Thiscall, four stack words,
// `ret 0x10`.
void NFS_THISCALL Broadcast_5a8ba0(void* self, unsigned key, void* second,
                                   void* third, unsigned target) {
    using DispatchFn = void NFS_THISCALL(void*, unsigned, void*, void*,
                                         unsigned);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    unsigned char* const link = At<unsigned char*>(self, 0x4);
    unsigned char* entry = link != nullptr ? link - 4 : nullptr;
    while (entry != bytes) {
        const unsigned tag = At<unsigned>(entry, 0x20);
        if (tag != 0 && target == tag) {
            void* const screen = At<void*>(entry, 0x1c);
            if (screen != nullptr) {
                ::nfs::CodeAt<DispatchFn>(0x005a4820u)(screen, key, second, third,
                                                target);
            }
        }
        unsigned char* const next = At<unsigned char*>(entry, 0x4);
        entry = next != nullptr ? next - 4 : nullptr;
    }
}

// 0x005A8D10, 155 bytes. Scrollerina: steps forward `count` times. With a
// non-empty list at +0x8 the view is first reset: +0x2C = first node of +0x8
// less 4, +0x24 and +0x28 = node +0x10 less 4 (null nodes -> null). Each
// step: with byte +0xA2 set, UI sound 0 (0x4AE8F0 on [0x911FA8]) and
// ScrollWrapped (0x5A51A0) by 1; otherwise sound 7 when +0x24 is already the
// node +0x14 less 4, sound 0 when not, and Scroll (0x5A5020) by 1.
// Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL StepForward_5a8d10(void* self, unsigned count) {
    static_cast<SliderRowList*>(self)->AdvanceFromStart(count);
}


// 0x005AFEE0, 100 bytes. Reads escaped lines (0x5AFE00, stdcall, which
// ignores ecx) until one carries printable text: after each read the
// leading control characters (nonzero, below 0x20 as signed shorts) of
// `out` are skipped, and the read repeats while nothing follows them and
// the reader's low byte answered 1. Answers what the last read answered.
// Thiscall with an unused self (the original parks ecx for the callee),
// four stack words, `ret 0x10`.
int NFS_THISCALL ReadTextLine_5afee0(void* self, short* out,
                                     const char* text, unsigned* position,
                                     unsigned limit) {
    using ReadFn = int NFS_STDCALL(short* out, const char* text,
                                   unsigned* position, unsigned limit);
    static_cast<void>(self);
    int answer;
    int index;
    do {
        answer = ::nfs::Named<ReadFn>(&::nfs::frontend::ReadEscapedLine_5afe00)(out, text, position, limit);
        index = 0;
        while (out[index] < 0x20 && out[index] != 0) {
            ++index;
        }
    } while (out[index] == 0 && static_cast<unsigned char>(answer) == 1);
    return answer;
}

// 0x005B12F0, 110 bytes: FEObject::SetName over the name (kText)
// and hash (kHash) fields. The old name is freed (0x652B10) and cleared,
// the hash set to -1; a non-null `name` is copied into a fresh block of its length plus
// one (0x652AD0, inline strlen and strcpy) and hashed (FEHashUpper
// 0x5AF1C0, from the copy) into the hash field. Thiscall, one stack word,
// `ret 0x4`.
template <unsigned kText, unsigned kHash>
void NFS_THISCALL SetName(void* self, const char* name) {
    using FreeFn = void(void*);
    using HashFn = unsigned(const char* text);
    if (At<void*>(self, kText) != nullptr) {
        ::nfs::memory::runtime::Release(At<void*>(self, kText));
        ::nfs::StoreWord<void*>(self, kText, nullptr);
    }
    At<int>(self, kHash) = -1;
    if (name == nullptr) {
        return;
    }
    char* const copy = static_cast<char*>(
        ::nfs::memory::runtime::Allocate(::nfs::TextLength(name) + 1));
    At<char*>(self, kText) = copy;
    ::nfs::CopyText(copy, name);
    At<unsigned>(self, kHash) =
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(At<const char*>(self, kText));
}

// 0x005B1B60, 124 bytes. Accumulates an object's position into `offset`
// on the way down to `target`: the object's own +0x1C/+0x20 (through its
// data at +0x2C) are added to offset[0]/[1] (each sum stored as float)
// when it is the target's parent (+0x10 equals `target`), answering 1.
// Otherwise a group (type +0x18 == 5) that holds the target (0x5AE890,
// thiscall) adds its own position and recurses into each child (list at
// +0x64, next at +0x4) with the same target and offset, answering 1; any
// other object answers 0. Cdecl, three arguments.
bool AccumulateOffset_5b1b60(void* target, void* object, float* offset) {
    using SelfFn = bool(void* target, void* object, float* offset);
    if (target == At<void*>(object, 0x10)) {
        void* const data = At<void*>(object, 0x2c);
        offset[0] = At<float>(data, 0x1c) + offset[0];
        offset[1] = At<float>(data, 0x20) + offset[1];
        return true;
    }
    if (At<int>(object, 0x18) != 5) {
        return false;
    }
    if (static_cast<FEGroup*>(object)->FindDescendant(
            reinterpret_cast<unsigned>(target)) == nullptr) {
        return false;
    }
    void* const data = At<void*>(object, 0x2c);
    offset[0] = At<float>(data, 0x1c) + offset[0];
    offset[1] = At<float>(data, 0x20) + offset[1];
    for (void* child = At<void*>(object, 0x64); child != nullptr;
         child = At<void*>(child, 0x4)) {
        ::nfs::Named<SelfFn>(&::nfs::frontend::AccumulateOffset_5b1b60)(target, child, offset);
    }
    return true;
}

// 0x005B5E50, 101 bytes. Renames a record of a hashed table: a record
// holding an object (+0x14) first takes it out of its bucket (+0x10 key
// mod +0x4, 16-byte buckets at +0x8; FEMinList::RemNode 0x5AEF40), the
// object, reread, is destroyed through slot 0 with 1 when present and
// +0x14 cleared; the record then takes its new text (0x5B5BB0, thiscall)
// and goes back into its bucket (0x5B5C30, thiscall). A record without an
// object only takes the text. Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL Rename_5b5e50(void* self, void* record, const char* text) {
    using RemoveFn = void NFS_THISCALL(void*, void*);
    using DeleteFn = void NFS_THISCALL(void*, int);
    using SetTextFn = bool NFS_THISCALL(void*, const char*);
    using AddFn = void NFS_THISCALL(void*, void*);
    void* const object = At<void*>(record, 0x14);
    if (object == nullptr) {
        ::nfs::Named<SetTextFn>(&::nfs::frontend::SetText_5b5bb0)(record, text);
        return;
    }
    const unsigned bucket =
        At<unsigned>(record, 0x10) % At<unsigned>(self, 0x4);
    ::nfs::CodeAt<RemoveFn>(0x005aef40u)(
        At<unsigned char*>(self, 0x8) + bucket * 16u, object);
    void* const owned = At<void*>(record, 0x14);
    if (owned != nullptr) {
        Slot<DeleteFn>(owned, 0x0)(owned, 1);
    }
    At<void*>(record, 0x14) = nullptr;
    ::nfs::Named<SetTextFn>(&::nfs::frontend::SetText_5b5bb0)(record, text);
    ::nfs::Named<AddFn>(&::nfs::frontend::AddToBucket_5b5c30)(self, record);
}


// Response kinds 0x200..0x204 other than 0x203 own a text parameter.
inline bool OwnsText(unsigned kind) {
    return kind >= 0x200 && kind <= 0x204 && kind != 0x203;
}

// 0x005BB260, 118 bytes. FEResponse::operator=: an owned text parameter
// (+0x4) is freed (0x652B10) and cleared; the kind (+0x0) is copied, and
// the parameter either copied as text (FEResponse::SetParam 0x5B6DF0) for
// a text kind or as a word; +0x8 is copied last. Thiscall, one stack
// word, `ret 0x4`; answers self.
void* NFS_THISCALL Assign_5bb260(void* self, const void* other) {
    using FreeFn = void(void*);
    using SetParamFn = void NFS_THISCALL(void* self, const char* name);
    if (OwnsText(At<unsigned>(self, 0x0))) {
        ::nfs::memory::runtime::Release(At<void*>(self, 0x4));
    }
    ::nfs::StoreWord<void*>(self, 0x4, nullptr);
    void* const source = const_cast<void*>(other);
    const unsigned kind = At<unsigned>(source, 0x0);
    At<unsigned>(self, 0x0) = kind;
    if (OwnsText(kind)) {
        ::nfs::Named<SetParamFn>(&::nfs::frontend::SetText_5b6df0)(self,
                                        At<const char*>(source, 0x4));
    } else {
        At<unsigned>(self, 0x4) = At<unsigned>(source, 0x4);
    }
    At<unsigned>(self, 0x8) = At<unsigned>(source, 0x8);
    return self;
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeFrontendRenderDepth() {
    NFS_OBJ(bss_0091D90C) = std::bit_cast<float>(0xc97423f0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a0380, nfs::frontend::Construct_5a0380);
NFS_DIAGNOSTIC_CODE(0x005a0380, nfs::frontend::Construct_5a0380);
NFS_BIND_CODE(0x005a3790, nfs::frontend::OnKey_5a3790);
NFS_DIAGNOSTIC_CODE(0x005a3790, nfs::frontend::OnKey_5a3790);
NFS_BIND_CODE(0x005a3b60, nfs::frontend::ShowRide_5a3b60);
NFS_DIAGNOSTIC_CODE(0x005a3b60, nfs::frontend::ShowRide_5a3b60);
NFS_BIND_CODE(0x005a45b0, nfs::frontend::Draw_5a45b0);
NFS_DIAGNOSTIC_CODE(0x005a45b0, nfs::frontend::Draw_5a45b0);
NFS_BIND_CODE(0x005a46a0, nfs::frontend::Draw_5a46a0);
NFS_DIAGNOSTIC_CODE(0x005a46a0, nfs::frontend::Draw_5a46a0);
NFS_BIND_CODE(0x005a5790, nfs::frontend::Unmark_5a5790);
NFS_DIAGNOSTIC_CODE(0x005a5790, nfs::frontend::Unmark_5a5790);
NFS_BIND_CODE(0x005a8ba0, nfs::frontend::Broadcast_5a8ba0);
NFS_DIAGNOSTIC_CODE(0x005a8ba0, nfs::frontend::Broadcast_5a8ba0);
NFS_BIND_CODE(0x005a8d10, nfs::frontend::StepForward_5a8d10);
NFS_DIAGNOSTIC_CODE(0x005a8d10, nfs::frontend::StepForward_5a8d10);
NFS_BIND_CODE(0x005afee0, nfs::frontend::ReadTextLine_5afee0);
NFS_DIAGNOSTIC_CODE(0x005afee0, nfs::frontend::ReadTextLine_5afee0);
NFS_BIND_CODE(0x005b12f0, nfs::frontend::SetName<0x14, 0x10>);
NFS_DIAGNOSTIC_CODE(0x005b12f0, nfs::frontend::SetName<0x14, 0x10>);
NFS_BIND_CODE(0x005b1b60, nfs::frontend::AccumulateOffset_5b1b60);
NFS_DIAGNOSTIC_CODE(0x005b1b60, nfs::frontend::AccumulateOffset_5b1b60);
NFS_BIND_CODE(0x005b5e50, nfs::frontend::Rename_5b5e50);
NFS_DIAGNOSTIC_CODE(0x005b5e50, nfs::frontend::Rename_5b5e50);
NFS_BIND_CODE(0x005bb260, nfs::frontend::Assign_5bb260);
NFS_DIAGNOSTIC_CODE(0x005bb260, nfs::frontend::Assign_5bb260);

NFS_BIND_CODE(0x00886680, nfs::frontend::InitializeFrontendRenderDepth);
NFS_DIAGNOSTIC_CODE(0x00886680, nfs::frontend::InitializeFrontendRenderDepth);
