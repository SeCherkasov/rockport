#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/interface_index_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/frontend/legacy/class_008a19e0.h"
#include "game/frontend/widgets/iconscroller.h"
#include "game/frontend/legacy/genericresult.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Scrollerina_FindSize(void* self);
void PublishField_515c00(void* field, unsigned value);
void* NFS_THISCALL LiftFileToFront_585820(void* self, const char* path);
}  // namespace nfs::frontend

// Declared here because the definitions live in a sibling file of the same
// wave. Where the original calls one of them by address, the call site names
// the code that lives there -- `CodeAt` -- and where it calls it by name, the
// declaration is copied word for word so that a signature drifting apart is a
// build error rather than a wrong call.
namespace nfs::frontend {
void NFS_THISCALL Measure_573170(void* self);
}  // namespace nfs::frontend

// 0x00586050 and 0x00589F10 are ours now; calling them by address
// would send the call back to this module instead of the game.
namespace nfs::sweep22 {
long double NFS_THISCALL CharWidth_586050(void* self, unsigned code,
                                          int previous, unsigned flags);
}  // namespace nfs::sweep22

// A run of leaves out of 0x00591DB0..0x00595510, the block that drives one
// on-screen list: the rows themselves (a pair of MSVC lists whose links point
// at a node's second word), the selection that walks them, the counters the
// scrollbar is fed, and the constructors of the half-dozen little objects the
// block hands around.
//
// Three shapes repeat here and are worth naming once.
//
// The first is the lookup at 0x00585820. It takes its object in ecx and a name
// on the stack, and the six wrappers at 0x00591DB0..0x00591E90 do nothing but
// forward both and pick one field out of the answer. Five of them never touch
// ecx at all, which is why they are thiscall here and not cdecl: the object
// arrives in the register and leaves in it. The sixth, 0x00591E90, loads the
// object from ds:0x0091D21C itself and is a plain cdecl.
//
// The second is `node = link ? link - 4 : nullptr`. The lists store the address
// of a node's second word, so a node is its link less four and the head's own
// link address is the sentinel. MSVC inlined the helper that does the
// subtraction, and the null test it left behind is kept: the head address is
// never null, so leaving it out would change nothing and prove nothing.
//
// The third is the constructor at 0x005951E0 with a vtable written over it
// afterwards. 0x00594F00 and 0x00594FD0 carry an inlined copy of the same field
// list; 0x00595270, 0x005953C0 and 0x00595510 call it.

namespace nfs::frontend {
}  // namespace nfs::frontend


namespace nfs::stl {
void* NFS_THISCALL ListLinkTail(void* self, unsigned value);
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl

namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::straight {
void NFS_THISCALL ClearRun_576bd0(void* self);
}  // namespace nfs::straight

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl

namespace nfs::frontend {
void ClearSubtree(void* node);
unsigned NFS_THISCALL IndexOf_586ca0(void* self, const void* wanted);
void MarkSubtree(void* node);
void* SelectByName(const char* name, const void* key);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
}  // namespace nfs::frontend

namespace nfs::frontend {

// Defined below, past its three callers: the constructor at 0x005951E0.
void* NFS_THISCALL Construct_5951e0(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth);
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// A link less four, and null left alone. See the note at the top of the file.
unsigned char* NodeOf(unsigned char* link) {
    return link != nullptr ? link - 4 : nullptr;
}


// 0x00573170 and 0x00586DC0. Both take their object in ecx and nothing else;
// the first is `ret`, the second is `ret` as well.
using Refresh573170 = void NFS_THISCALL(void*);
using Settle586dc0 = void NFS_THISCALL(void*);



// 0x005251E0 and 0x005251A0, both plain `ret` with two arguments. The sibling
// at 0x00524850 is ours and is called by name.

// 0x00515C00, 0x00515D70 and 0x00515E90 -- all three plain `ret`, cdecl.
using Report515c00 = void(void*, unsigned);
using Format515d70 = int (void*, const char*, void*);

// 0x006547A0. `ret 8`, object in ecx, a buffer and a flag on the stack.
using Fetch6547a0 = void NFS_THISCALL(void*, void*, unsigned);

}  // namespace

// ---------------------------------------------------------------------------
// The lookup wrappers.


// ---------------------------------------------------------------------------

// A node goes on the tail of the list whose sentinel is at +0x08, the count at
// +0x18 goes up by one, and the two objects that keep a cursor are told. The
// cursor at +0x2C is only filled in when it was empty: the first row inserted
// becomes the selected one, later ones do not move it.
void NFS_THISCALL LinkThenSettle_5922b0(void* self, void* item) {
    static_cast<SliderRowList*>(self)->AdoptRow(static_cast<OptionRow*>(item));
}

// Two lists walked in step: the rows off +0x08 and the objects off +0x28. The
// answer is the row that stands where the wanted object stands, or null when
// either walk runs into its own sentinel first. Whichever of the two runs out
// of links first ends the search.
void* NFS_THISCALL Counterpart_592490(void* self, const void* key) {
    return static_cast<SliderRowList*>(self)->RowForDatum(key);
}

// Physical marked-row navigation entry: ECX=list, direction, AL, RET4.
bool NFS_THISCALL StepSelection_592500(void* self, int direction) {
    return static_cast<SliderRowList*>(self)->StepSelectedRow(direction) != 0;
}

// The whole list walked once, the row and its object side by side. The byte at
// +0x28 of a row is set when its object is live and is not the one at +0x24,
// cleared when the object is not live, and left alone in the one case where the
// object is live and *is* the one at +0x24 -- the `je` lands past both stores.
void NFS_THISCALL MarkRows_592600(void* self) {
    static_cast<SliderRowList*>(self)->SynchronizeRowFlags();
}

// Three counters and the position of the object at +0x24 handed to the object
// at +0x34. The position is computed first: the original calls the search and
// only then reads the three fields.
void NFS_THISCALL ForwardCounts_592680(void* self) {
    if (At<unsigned char>(self, 0xa0) == 0) {
        return;
    }
    const unsigned index =
        ::nfs::frontend::IndexOf_586ca0(self, At<void*>(self, 0x24));
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(Bytes(self, 0x34))->Update(
        __builtin_bit_cast(int, At<unsigned>(self, 0x18)),
        __builtin_bit_cast(int, At<unsigned>(self, 0x1c)),
        __builtin_bit_cast(int, At<unsigned>(self, 0x20)),
        __builtin_bit_cast(int, index));
}

// A row is marked live and its counterpart marked changed, unless the
// counterpart is the selected one. The byte at +0x14 goes in before the search,
// not after: the search reads it.
void NFS_THISCALL MarkPeer_592710(void* self, void* item) {
    static_cast<SliderRowList*>(self)->EnableDatum(item);
}

// Which of the two ends the cursor sits on decides which subtree is marked and
// which key is selected. Neither 0x0016A259 nor 0x001CA7C0 is an address: both
// are below the image and are keys, not pointers.


// Sixty-three turns of three words each -- 0x2F4 bytes of the object zeroed
// before the run at the end of it is cleared. The stores go through a volatile
// pointer on purpose: at -O3 a plain loop of zero stores becomes a call to
// memset, and the original makes no call there.
//
// The object comes back in eax. MSVC read ecx after the call to do it, which
// only works because 0x00576BD0 does not write the register; there is no such
// bargain on our side and the value is simply kept.
void* NFS_THISCALL FEMarkerManager_Default(void* self) {
    volatile unsigned* slot = reinterpret_cast<volatile unsigned*>(self);
    for (unsigned left = 0x3fu; left != 0u; --left) {
        slot[0] = 0u;
        slot[1] = 0u;
        slot[2] = 0u;
        slot += 3;
    }
    ::nfs::straight::ClearRun_576bd0(self);
    return self;
}

// The circular list whose sentinel is the object itself, unlinked node by node
// and given back to gFastMem at 0x1C bytes apiece. The size is the one the
// instruction stream carries: FastMem::Free reads no header and picks the free
// list from the number it is handed.
void NFS_THISCALL DrainNodes_594310(void* self) {
    unsigned char* node = At<unsigned char*>(self, 0);
    while (node != static_cast<unsigned char*>(self)) {
        unsigned char* const next = At<unsigned char*>(node, 0);
        unsigned char* const previous = At<unsigned char*>(node, 4);
        At<unsigned char*>(previous, 0) = next;
        At<unsigned char*>(next, 4) = previous;
        memory::FastMemFree(memory::kFastMem, node, 0x1cu, nullptr);
        node = At<unsigned char*>(self, 0);
    }
}

// The last word of one entry of the table of 0x30-byte records at 0x0092D848:
// the count sits at +0x0C and the array at +0x04. An empty entry answers zero.
unsigned LastOfEntry_5947c0(unsigned index) {
    unsigned char* const entry =
        ::nfs::OpaqueAt<unsigned char>(::nfs::sim::RegisteredInterfaceIndices::Address()) + index * 0x30u;
    const unsigned count = At<unsigned>(entry, 0xc);
    if (count == 0u) {
        return 0u;
    }
    return At<unsigned*>(entry, 4)[count - 1u];
}

// A half-open range of words copied out, the answer being the end of what was
// written. The length is the distance rounded down to a whole number of words
// -- an arithmetic shift right by two and back, which is not the same as a
// division for a range that runs backwards.
void* NFS_STDCALL CopyThenAdvance_594880(const void* first, const void* last,
                                         void* out) {
    const int distance =
        static_cast<int>(reinterpret_cast<unsigned>(last) -
                         reinterpret_cast<unsigned>(first));
    const unsigned bytes = static_cast<unsigned>((distance >> 2) * 4);
    return static_cast<unsigned char*>(
               ::nfs::memory::Copy(out, first, bytes)) +
           bytes;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ListLinkTailFn = decltype(::nfs::stl::ListLinkTail);

// Three of a shape: hash the name, look it up in the container at +0x10, and
// hang what came back on the tail of the list at +0x08. The lookup differs and
// nothing else does.
void* NFS_THISCALL Select_594960(void* self, const char* name) {
    const unsigned key = ::nfs::str::HashUpperUnsigned(name);
    void* const found =
        FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)), key, FEObjectKind::Text);
    if (found != nullptr) {
        ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(Bytes(self, 8),
                                 reinterpret_cast<unsigned>(found));
    }
    return found;
}

void* NFS_THISCALL Select_5949a0(void* self, const char* name) {
    const unsigned key = ::nfs::str::HashUpperUnsigned(name);
    void* const found =
        FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)), key, FEObjectKind::Image);
    if (found != nullptr) {
        ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(Bytes(self, 8),
                                 reinterpret_cast<unsigned>(found));
    }
    return found;
}

void* NFS_THISCALL Select_5949e0(void* self, const char* name) {
    const unsigned key = ::nfs::str::HashUpperUnsigned(name);
    void* const found = ::nfs::frontend::SelectByName(
        static_cast<const char*>(At<void*>(self, 0x10)),
        reinterpret_cast<const void*>(key));
    if (found != nullptr) {
        ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(Bytes(self, 8),
                                 reinterpret_cast<unsigned>(found));
    }
    return found;
}

// ---------------------------------------------------------------------------
// The constructors.
//
// The two dwords at +0x1C and +0x20 are written as immediates -- they read as
// -276.0f and -10.0f, but they are put down here as the bit patterns the
// original puts down, which is what the checks compare. +0x04 and +0x08 are
// not written, and that is not an omission on our side.

namespace {

// The field list 0x005951E0 carries, inlined into 0x00594F00 and 0x00594FD0
// exactly as MSVC inlined it.
void FillCommon(void* self) {
    At<unsigned>(self, 0x0c) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x1c) = 0xc38a0000u;  // -276.0f
    At<unsigned>(self, 0x20) = 0xc1200000u;  // -10.0f
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned char>(self, 0x29) = 0u;
    At<unsigned char>(self, 0x2a) = 0u;
    At<unsigned char>(self, 0x28) = 1u;
    At<unsigned>(self, 0x34) = 0u;
    At<unsigned>(self, 0x38) = 0u;
    At<unsigned>(self, 0x3c) = 0u;
    At<unsigned>(self, 0x40) = 0u;
    At<unsigned>(self, 0x44) = 0u;
    At<unsigned>(self, 0x48) = 0u;
}

// The seconds-to-milliseconds conversion three of these constructors share:
// times 4000.0 at 0x00893718, plus 0.5 at 0x008933D4, then truncated toward
// zero by the CRT's _ftol at 0x007C4B80. The multiply and the add stay on the
// x87 stack at eighty bits -- there is no store to a float in between -- so the
// whole expression is written in one go here as well.
unsigned Scaled(float seconds) {
    return static_cast<unsigned>(static_cast<long long>(
        seconds * *::nfs::OpaqueAt<const float>(NFS_AT(sharedFloat4000)) +
        *::nfs::OpaqueAt<const float>(NFS_AT(sharedGeneralHalf))));
}

}  // namespace

void* NFS_THISCALL Construct_594f00(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth) {
    FillCommon(self);
    At<unsigned>(self, 0x2c) = first;
    At<unsigned>(self, 0x30) = second;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1970);
    At<unsigned>(self, 0x4c) = third;
    At<unsigned>(self, 0x50) = fourth;
    return self;
}

void* NFS_THISCALL Construct_594fd0(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth,
                                    unsigned fifth, unsigned sixth) {
    FillCommon(self);
    At<unsigned>(self, 0x2c) = first;
    At<unsigned>(self, 0x30) = second;
    At<unsigned>(self, 0x4c) = third;
    At<unsigned>(self, 0x50) = fourth;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1970, 0x38);
    At<unsigned>(self, 0x54) = fifth;
    At<unsigned>(self, 0x58) = sixth;
    return self;
}

void* NFS_THISCALL Construct_5950f0(void* self, unsigned first, unsigned second,
                                    float third, unsigned fourth) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A19E0*>(self);
    FillCommon(self);
    At<unsigned>(self, 0x2c) = first;
    At<unsigned>(self, 0x30) = second;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1970, 0x70);
    At<unsigned>(self, 0x4c) = Scaled(third);
    obj->field_50 = fourth;
    return self;
}

// A buffer of eight words is what the original opens (`sub esp,0x20`), and only
// its first word is ever named here; 0x006547A0 is what fills the rest.
void NFS_THISCALL Emit_595170(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_008A19E0*>(self);
    unsigned local[8];
    ::nfs::CodeAt<Report515c00>(0x00515c00u)(object->field_2c,
                                         object->field_50);
    ::nfs::CodeAt<Fetch6547a0>(0x006547a0u)(Bytes(self, 0x4c), local, 0u);
    ::nfs::frontend::FEString::Format(
        object->field_30, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),
        local);
}

// The last three go through 0x005951E0 and then write their own vtable over
// what it left. The order the trailing fields are written in is the original's:
// +0x5C before the vtable in the first of them, after it in the third.
void* NFS_THISCALL Construct_595270(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth,
                                    unsigned fifth, unsigned sixth,
                                    unsigned seventh) {
    Construct_5951e0(self, first, second, third, seventh);
    At<unsigned>(self, 0x5c) = sixth;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1970, 0xe0);
    At<unsigned>(self, 0x54) = fourth;
    At<unsigned>(self, 0x58) = fifth;
    return self;
}

void* NFS_THISCALL Construct_5953c0(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth) {
    auto* const genericresult = static_cast<::nfs::frontend::GenericResult*>(self);
    Construct_5951e0(self, first, second, third, fourth);
    genericresult->field_0 = NFS_AT(rdata_008A1970, 0x118);
    return self;
}

// The fourth argument of the inner constructor is a constant zero here; the
// fourth argument of this one goes to +0x54 instead.
void* NFS_THISCALL Construct_595510(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth,
                                    float fifth, unsigned sixth) {
    Construct_5951e0(self, first, second, third, 0u);
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1970, 0x150);
    At<unsigned>(self, 0x54) = fourth;
    At<unsigned>(self, 0x58) = Scaled(fifth);
    At<unsigned>(self, 0x5c) = sixth;
    return self;
}

// 0x005951E0, 7 callers. thiscall, `ret 0x10`.
//
// A constructor. The two dwords at +0x1C and +0x20 are written as immediates
// (`c7 40 1c 00 00 8a c3`, `c7 40 20 00 00 20 c1`); they read as -276.0f and
// -10.0f, but they are put down here as the bit patterns the original puts
// down, which is what the check compares.
//
// +4 and +8 are not written. That is not an omission on our side.
void* NFS_THISCALL Construct_5951e0(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth) {
    auto* const genericresult = static_cast<::nfs::frontend::GenericResult*>(self);
    genericresult->field_c = 0u;
    genericresult->field_10 = 0u;
    genericresult->field_14 = 0u;
    genericresult->field_18 = 0u;
    genericresult->field_1c = 0xc38a0000u;  // -276.0f
    genericresult->field_20 = 0xc1200000u;  // -10.0f
    genericresult->field_24 = 0u;
    genericresult->field_29 = 0u;
    genericresult->field_2a = 0u;
    genericresult->field_28 = 1u;
    genericresult->field_34 = 0u;
    genericresult->field_38 = 0u;
    genericresult->field_3c = 0u;
    genericresult->field_40 = 0u;
    genericresult->field_44 = 0u;
    genericresult->field_48 = 0u;
    At<unsigned>(self, 0x2c) = first;
    At<unsigned>(self, 0x30) = second;
    genericresult->field_0 = NFS_AT(rdata_008A1970, 0xa8);
    At<unsigned>(self, 0x4c) = third;
    At<unsigned>(self, 0x50) = fourth;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005922b0, nfs::frontend::LinkThenSettle_5922b0);
NFS_DIAGNOSTIC_CODE(0x005922b0, nfs::frontend::LinkThenSettle_5922b0);
NFS_BIND_CODE(0x00592490, nfs::frontend::Counterpart_592490);
NFS_DIAGNOSTIC_CODE(0x00592490, nfs::frontend::Counterpart_592490);
NFS_BIND_CODE(0x00592500, nfs::frontend::StepSelection_592500);
NFS_DIAGNOSTIC_CODE(0x00592500, nfs::frontend::StepSelection_592500);
NFS_BIND_CODE(0x00592600, nfs::frontend::MarkRows_592600);
NFS_DIAGNOSTIC_CODE(0x00592600, nfs::frontend::MarkRows_592600);
NFS_BIND_CODE(0x00592680, nfs::frontend::ForwardCounts_592680);
NFS_DIAGNOSTIC_CODE(0x00592680, nfs::frontend::ForwardCounts_592680);
NFS_BIND_CODE(0x00592710, nfs::frontend::MarkPeer_592710);
NFS_DIAGNOSTIC_CODE(0x00592710, nfs::frontend::MarkPeer_592710);
NFS_BIND_CODE(0x00594270, nfs::frontend::FEMarkerManager_Default);
NFS_DIAGNOSTIC_CODE(0x00594270, nfs::frontend::FEMarkerManager_Default);
// 0x00594350 is the byte-for-byte twin of 0x00594310.
NFS_BIND_CODE(0x00594310, nfs::frontend::DrainNodes_594310);
NFS_DIAGNOSTIC_CODE(0x00594310, nfs::frontend::DrainNodes_594310);
NFS_BIND_CODE(0x00594350, nfs::frontend::DrainNodes_594310);
NFS_DIAGNOSTIC_CODE(0x00594350, nfs::frontend::DrainNodes_594310);
NFS_BIND_CODE(0x005947c0, nfs::frontend::LastOfEntry_5947c0);
NFS_DIAGNOSTIC_CODE(0x005947c0, nfs::frontend::LastOfEntry_5947c0);
NFS_BIND_CODE(0x00594880, nfs::frontend::CopyThenAdvance_594880);
NFS_DIAGNOSTIC_CODE(0x00594880, nfs::frontend::CopyThenAdvance_594880);
NFS_BIND_CODE(0x00594960, nfs::frontend::Select_594960);
NFS_DIAGNOSTIC_CODE(0x00594960, nfs::frontend::Select_594960);
NFS_BIND_CODE(0x005949a0, nfs::frontend::Select_5949a0);
NFS_DIAGNOSTIC_CODE(0x005949a0, nfs::frontend::Select_5949a0);
NFS_BIND_CODE(0x005949e0, nfs::frontend::Select_5949e0);
NFS_DIAGNOSTIC_CODE(0x005949e0, nfs::frontend::Select_5949e0);
NFS_BIND_CODE(0x00594f00, nfs::frontend::Construct_594f00);
NFS_DIAGNOSTIC_CODE(0x00594f00, nfs::frontend::Construct_594f00);
NFS_BIND_CODE(0x00594fd0, nfs::frontend::Construct_594fd0);
NFS_DIAGNOSTIC_CODE(0x00594fd0, nfs::frontend::Construct_594fd0);
NFS_BIND_CODE(0x005950f0, nfs::frontend::Construct_5950f0);
NFS_DIAGNOSTIC_CODE(0x005950f0, nfs::frontend::Construct_5950f0);
NFS_BIND_CODE(0x00595170, nfs::frontend::Emit_595170);
NFS_DIAGNOSTIC_CODE(0x00595170, nfs::frontend::Emit_595170);
NFS_BIND_CODE(0x00595270, nfs::frontend::Construct_595270);
NFS_DIAGNOSTIC_CODE(0x00595270, nfs::frontend::Construct_595270);
NFS_BIND_CODE(0x005953c0, nfs::frontend::Construct_5953c0);
NFS_DIAGNOSTIC_CODE(0x005953c0, nfs::frontend::Construct_5953c0);
NFS_BIND_CODE(0x00595510, nfs::frontend::Construct_595510);
NFS_DIAGNOSTIC_CODE(0x00595510, nfs::frontend::Construct_595510);
NFS_BIND_CODE(0x005951e0, nfs::frontend::Construct_5951e0);
NFS_DIAGNOSTIC_CODE(0x005951e0, nfs::frontend::Construct_5951e0);
