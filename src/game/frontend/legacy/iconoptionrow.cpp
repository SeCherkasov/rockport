#include "game/frontend/map/map_icon_categories.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/widget_construction_prefix.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned PackRecord_51a180(void* record);
void NFS_THISCALL Recolour_51f940(void* self, void* sink, unsigned name, unsigned colour);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str
namespace nfs::sweep22 {
int NFS_THISCALL PushFrame_588350(void* self, void* frame);
}  // namespace nfs::sweep22



// 0x00530DF0, 331 bytes, thiscall, `ret 8` -- `this` in ecx (`mov edi,ecx` at
// 0x00530E0C) and two stack words. Three callers: 0x00531060, 0x00531350 and
// 0x005486A0. The answer is whatever PushFrame_588350 left, which is the last
// thing the body does.
//
// The exception frame at the head (`push -1`, `push 0x86F5A4`, the fs:0
// chain) and the three writes into it -- [esp+0x20] at 0x00530E2A and
// 0x00530E74, [esp+0x14] at 0x00530E1E, [esp+0x2c] at 0x00530E6A and
// 0x00530E70 -- are MSVC's unwind bookkeeping around the allocation. The
// module is built `-fno-exceptions`; none of it is reproduced. What that
// leaves is one object built and hung on the screen.
//
// 0x4C bytes come off 0x00652AD0 and, when there are any:
//
//   the byte at 0x00530E3C is asked of [0x0091CF90]+0x10 plus 0x38 with the
//   second word as the mask -- our FieldMeetsMask<0x8>; it is computed before
//   the object is initialised and lands at made+0x48 afterwards;
//   WidgetConstructionPrefix::Initialize clears the run with a one;
//   made+0x00 = 0x0089C360 (the vtable), made+0x38 = the second word,
//   made+0x3C = the first, made+0x40 = 0 and made+0x49 = 0.
//
// A null allocation leaves the row null and the original goes on through it:
// the writes at 0x00530F0F and the call at 0x00530EFB take it as it is. That
// is the original's own behaviour and it is kept.
//
// The table at 0x008F3AB8 has seventeen rows of 0x14 bytes; the search at
// 0x00530E83 compares the word at row+4 against the second argument and stops
// on the first match, and when nothing matches the original falls out with
// `mov eax,0x8f3ab8` -- row zero, not a null. The format string at row+8 goes
// through HashFormatted with a single zero behind it (0x00530EA8) and the hash
// picks an entry out of the screen named at self+0x10: LookupName, then
// FindByMatcher. Only when both answer does the entry give up its packed
// record (PackRecord_51a180) and its +0x24; otherwise the pair stays (-1, 0),
// set at 0x00530EA1 and 0x00530EA5.
//
// The tail is three calls with one shared push. 0x00530EE6..0x00530EE8 push
// the colour, the value and "OPTION_ICON_", and 0x00573D10 takes only the last
// of the three off; the other two are then Recolour_51f940's second and third
// words, behind the hash 0x00573D10 answered. `make calls` sees three calls
// here because the original makes three.

namespace nfs::frontend {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00652AD0: the five-byte relay onto the allocator. cdecl over one word.
// Ours (::nfs::memory::runtime::Allocate), hence CodeAt.

// 0x0056D540: ours, nfs::shape5::FieldMeetsMask<0x8u>. thiscall, `ret 4`.
using MeetsMaskFn = unsigned char NFS_THISCALL(void* self, unsigned mask);

// 0x00573140: ours, nfs::str::HashFormatted. cdecl, variadic.
using HashFormattedFn = unsigned(const char* format, ...);

// 0x00516AF0 and 0x005B8550: ours, nfs::frontend::LookupName and FindByMatcher.
// Both thiscall, both `ret 4`.

// 0x0051A180: ours, nfs::frontend::PackRecord_51a180. cdecl, one word.
using PackRecordFn = unsigned(void* record);

// 0x00573D10 and 0x00573D80: thiscall, `ret 4`, both still the original's.
using KeyFn = unsigned NFS_THISCALL(void* self, const char* prefix);

// 0x0051F940: ours, nfs::frontend::Recolour_51f940. thiscall, `ret 0xc`.
using RecolourFn = void NFS_THISCALL(void* self, void* sink, unsigned name,
                                     unsigned colour);

// 0x00588350: ours, nfs::sweep22::PushFrame_588350. thiscall, `ret 4`.
using PushFrameFn = int NFS_THISCALL(void* self, void* frame);

}  // namespace

int NFS_THISCALL WorldMap_AddMapItemOption(void* self, unsigned label,
                                           unsigned group) {
    void* row = ::nfs::memory::runtime::Allocate(0x4cu);
    if (row != nullptr) {
        void* const settings = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
        const unsigned char lit = ::nfs::CodeAt<MeetsMaskFn>(0x0056d540u)(
            static_cast<unsigned char*>(settings) + 0x38, group);

        static_cast<::nfs::frontend::WidgetConstructionPrefix*>(row)->Initialize(1u);

        At<unsigned>(row, 0x00) = NFS_AT(rdata_0089C334, 0x2c);
        At<unsigned>(row, 0x38) = group;
        At<unsigned>(row, 0x3c) = label;
        At<unsigned>(row, 0x40) = 0u;
        At<unsigned char>(row, 0x48) = lit;
        At<unsigned char>(row, 0x49) = 0;
    }

    const auto& category = MapIconCategories::FindByMask(group);
    const unsigned key = ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
        category.itemFormat, 0);

    unsigned colour = 0xffffffffu;
    unsigned value = 0u;

    const char* const screen = At<const char*>(self, 0x10);
    if (screen != nullptr) {
        void* const owner =
            ScreenPackageStack::FindCurrentPackage(screen);
        if (owner != nullptr) {
            void* const node = static_cast<FEPackage*>(owner)->FindObjectByHash(key);
            if (node != nullptr) {
                colour = ::nfs::Named<PackRecordFn>(&::nfs::frontend::PackRecord_51a180)(node);
                value = At<unsigned>(node, 0x24);
            }
        }
    }

    const unsigned icon =
        ::nfs::CodeAt<KeyFn>(0x00573d10u)(self, Text(NFS_AT(rdata_0089D8F8)));
    ::nfs::Named<RecolourFn>(&::nfs::frontend::Recolour_51f940)(
        row, reinterpret_cast<void*>(icon), value, colour);

    At<unsigned>(row, 0x44) =
        ::nfs::CodeAt<KeyFn>(0x00573d80u)(self, Text(NFS_AT(rdata_0089D8E8)));

    return ::nfs::Named<PushFrameFn>(&::nfs::sweep22::PushFrame_588350)(self, row);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00530df0, nfs::frontend::WorldMap_AddMapItemOption);
NFS_DIAGNOSTIC_CODE(0x00530df0, nfs::frontend::WorldMap_AddMapItemOption);
