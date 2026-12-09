#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/text/text_input_field.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/widgets/festring.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/iconscroller.h"
#include "game/frontend/screens/iconscrollermenu.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL DrainNodes_594310(void* self);
void NFS_THISCALL LinkThenSettle_5922b0(void* self, void* item);
void* NFS_THISCALL LiftFileToFront_585820(void* self, const char* path);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep22 {
void* NFS_THISCALL ExpandRecord_58bbd0(void* self, unsigned key);
}  // namespace nfs::sweep22
namespace nfs::world {
}  // namespace nfs::world


// AddRow, Callback, Construct, Destroy and others, zFe2.obj.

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

}  // namespace

// 0x00592F10, 226 bytes. Pointer input of the scroller: the drag +0x34 is
// stepped (0x589900); with a widget at +0x14 and the cursor (0x515960)
// inside it (0x54e760), the wheel (0x515990) below 0.0 (0x890968) posts
// 0x39FEFFD and above it posts 0x18C32A to package +0x18 (0x516c90 on
// [0x91cadc]); the step is 1 or -1, to slot +0x38 of the table when byte
// +0x28 is set, else slot +0x34. A zero or unordered wheel does nothing.
// Answers false without a widget or outside it, true otherwise.
// Masks: 0x5 with jp (0x00592F72), 0x41 with jne (0x00592FB0).
// Thiscall, no stack words, bare ret.


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

}  // namespace

// 0x00594D50, 171 bytes. Steps the ticker: while the countdown +0x10 is
// live (neither 0 nor 0x7FFFFFFF) and still running (0x654870 with the
// argument answers non-zero) nothing is shown anew. Otherwise, with
// messages left (+0xC above 0), the first message of the ring +0x14 is
// printed into the object [+0x0] (0x515d70), the countdown is set to
// +0x4 * 4000.0 + 0.5 truncated by _ftol (0x893718, 0x8933D4), the text
// freed (0x652b10), the node unlinked and freed (0x466440) and +0xC
// counted down. The object is shown (0x514cc0) while messages remain
// (non-zero +0xC) or the countdown is live, else hidden (0x514c70).
// Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Step_594d50(void* self, unsigned elapsed) {
    using CountdownFn = int NFS_THISCALL(void*, unsigned);
    using PrintFn = int (void*, const char*, ...);
    unsigned char* const countdown = static_cast<unsigned char*>(self) + 0x10;
    const int live = At<int>(countdown, 0x0);
    const bool running =
        live != 0 && live != 0x7fffffff &&
        ::nfs::CodeAt<CountdownFn>(0x00654870u)(countdown, elapsed) != 0;
    if (!running && At<int>(self, 0xc) > 0) {
        unsigned char* const first = At<unsigned char*>(self, 0x14);
        char* const text = At<char*>(first, 0x8);
        ::nfs::frontend::FEString::Format(At<void*>(self, 0x0), text);
        At<int>(countdown, 0x0) = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(At<float>(self, 0x4)) *
                NFS_OBJ(sharedFloat4000) +
            NFS_OBJ(sharedGeneralHalf));
        ::nfs::memory::runtime::Release(text);
        unsigned char* const node = At<unsigned char*>(self, 0x14);
        unsigned char* const next = At<unsigned char*>(node, 0x0);
        unsigned char* const previous = At<unsigned char*>(node, 0x4);
        At<unsigned char*>(previous, 0x0) = next;
        At<unsigned char*>(next, 0x4) = previous;
        ::nfs::memory::PooledListNodes::Release(node);
        At<int>(self, 0xc) = At<int>(self, 0xc) - 1;
    }
    if (At<int>(self, 0xc) == 0) {
        const int left = At<int>(countdown, 0x0);
        if (left == 0 || left == 0x7fffffff) {
            FEObject::HideTree(static_cast<FEObject*>(At<void*>(self, 0x0)));
            return;
        }
    }
    FEObject::ShowTree(static_cast<FEObject*>(At<void*>(self, 0x0)));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

}  // namespace

// 0x005981A0, 54 bytes. A callback registered by 0x005981E0: the package
// named at 0x008A1D40 (FEPackageManager::FindFEPackageData 0x00585820 on
// [0x0091D21C], thiscall, `ret 0x4`) with a root (+0x1C) has object
// 0x505E82BF looked up under the root's +0x10 (FEngFindObject 0x00524850,
// cdecl), and 0x00514CC0 (cdecl, one word) is reached with it by a tail
// jump that overwrites our own argument slot. The argument is unread.
// cdecl, bare `ret`.
using Find5981a0Fn = void* NFS_THISCALL(void* self, const char* name);

void Callback_5981a0(void*) {
    void* const package = ::nfs::Named<Find5981a0Fn>(&::nfs::frontend::LiftFileToFront_585820)(
        NFS_OBJ(bss_0091D21C),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1D40)));
    if (package == nullptr) {
        return;
    }
    void* const root = At<void*>(package, 0x1c);
    if (root == nullptr) {
        return;
    }
    void* const object = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(root, 0x10)), 0x505e82bfu);
    FEObject::ShowTree(reinterpret_cast<FEObject*>(object));
}

}  // namespace nfs::frontend



namespace nfs::frontend {
// 0x0059B2A0, 21 bytes. Escapes the text input at +0x24 (0x005991B0, when
// present) and clears byte +0x28. Thiscall, no stack words, `ret`.
void NFS_THISCALL Escape_59b2a0(void* self) {
    TextInputField* const input = At<TextInputField*>(self, 0x24u);
    if (input != nullptr) {
        input->EscapePressed();
    }
    At<unsigned char>(self, 0x28u) = 0;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0059B3B0, 189 bytes. Adds a row to the list: the string named by the
// first argument (0x5af1c0) is looked up in the package +0x4 (0x5251e0);
// without it 0 is answered. A 0x2C-byte row (0x652ad0) is built on it
// (0x58eec0); with a second name its image (0x5251a0) goes to the row's
// +0x14, and a missing image answers 0 (the row is left behind, as in the
// original). The row is linked (0x5922b0) and answered. The EH frame is
// dropped. Thiscall, two stack words, `ret 0x8`.
void* NFS_THISCALL AddRow_59b3b0(void* self, const char* name,
                                 const char* image) {
    using HashFn = unsigned(const char*);
    using BuildFn = void* NFS_THISCALL(void*, void*);
    using LinkFn = void NFS_THISCALL(void*, void*);
    void* const text = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x4)),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name), FEObjectKind::Text);
    if (text == nullptr) {
        return nullptr;
    }
    void* const memory = ::nfs::memory::runtime::Allocate(0x2c);
    void* row = nullptr;
    if (memory != nullptr) {
        row = ::nfs::CodeAt<BuildFn>(0x0058eec0u)(memory, text);
    }
    if (image != nullptr) {
        void* const found = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x4)),
            ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(image), FEObjectKind::Image);
        if (found == nullptr) {
            return nullptr;
        }
        At<void*>(::nfs::Opaque(row), 0x14) = found;
    }
    ::nfs::Named<LinkFn>(&::nfs::frontend::LinkThenSettle_5922b0)(self, row);
    return row;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0059B710, 118 bytes. Resets the scroller to its first row: with ring
// +0x8 non-empty the slot +0x2C becomes its first node less 4 (or 0) and
// both the selection +0x24 and top +0x28 the first node of ring +0x10
// less 4 (or 0). With the argument set the view is refreshed through slot
// +0x4 and, with a scroll bar (+0xA0), the bar +0x34 updated (0x589870)
// with +0x18, +0x1C, +0x20 and the selection's index (0x586ca0). Answers
// 1, or 0 for an empty ring. Thiscall, one stack word, `ret 0x4`.
bool NFS_THISCALL ResetToFirst_59b710(void* self, unsigned char refresh) {
    using RefreshFn = void NFS_THISCALL(void*);
    using IndexFn = int NFS_THISCALL(void*, void*);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    unsigned char* const slot = At<unsigned char*>(self, 0x8);
    if (slot == bytes + 0x8) {
        return false;
    }
    At<void*>(self, 0x2c) = slot != nullptr ? slot - 4 : nullptr;
    unsigned char* const row = At<unsigned char*>(self, 0x10);
    void* const first = row != nullptr ? row - 4 : nullptr;
    At<void*>(self, 0x24) = first;
    At<void*>(self, 0x28) = first;
    if (refresh == 0) {
        return true;
    }
    Slot<RefreshFn>(self, 0x4)(self);
    if (At<unsigned char>(self, 0xa0) == 0) {
        return true;
    }
    const int index =
        ::nfs::CodeAt<IndexFn>(0x00586ca0u)(self, At<void*>(self, 0x24));
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(bytes + 0x34)->Update(
        At<int>(self, 0x18), At<int>(self, 0x1c), At<int>(self, 0x20), index);
    return true;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0059CA80, 218 bytes. Getaway distance meter constructor. HUD element
// base: table 0x8A1E80, empty ring +0x8, package +0x10 (second argument),
// mask +0x18 = 0x200, +0x1C..+0x24 and byte +0x28 cleared; the listener
// at +0x30 (table 0x890970, owner +0x34 = first argument) is added to the
// owner's list (0x5d7930 with 0x5654A0). Then tables 0x8A1EE8 at +0x0
// and 0x8A1EE0 at +0x30 (the passing 0x8A0318 is a dead store), +0x38
// cleared, the element named "GetawayDistanceMeter" expanded (0x58bbd0),
// and the objects "Getaway_Distance_Bar" and "Distance_Number" of the
// package (0x524850, names through 0x5af1c0) kept at +0x3C and +0x40. The
// third argument is not read. Answers self. The EH frame is dropped.
// Thiscall, three stack words, `ret 0xc`.
void* NFS_THISCALL Construct_59ca80(void* self, void* owner, void* package,
                                   unsigned /*unused*/) {
    using AddFn = void* NFS_THISCALL(void*, unsigned, void*);
    using HashFn = unsigned(const char*);
    using ExpandFn = void* NFS_THISCALL(void*, unsigned);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    At<void*>(self, 0x8) = bytes + 0x8;
    At<void*>(self, 0xc) = bytes + 0x8;
    At<void*>(self, 0x10) = package;
    At<unsigned>(self, 0x18) = 0x200;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::CodeAt<AddFn>(0x005d7930u)(owner, CodeAddress(0x005654a0u), bytes + 0x30);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x78);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1EE0, 0x8);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A1EE0);
    At<unsigned>(self, 0x38) = 0;
    ::nfs::Named<ExpandFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
        self, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(ImageText(NFS_AT(rdata_008A1EF0))));
    At<void*>(self, 0x3c) = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(package),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(ImageText(NFS_AT(rdata_008A1EC8))));
    At<void*>(self, 0x40) = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(package),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(ImageText(NFS_AT(rdata_008A1EB8))));
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00594d50, nfs::frontend::Step_594d50);
NFS_DIAGNOSTIC_CODE(0x00594d50, nfs::frontend::Step_594d50);
NFS_BIND_CODE(0x005981a0, nfs::frontend::Callback_5981a0);
NFS_DIAGNOSTIC_CODE(0x005981a0, nfs::frontend::Callback_5981a0);
NFS_BIND_CODE(0x0059b2a0, nfs::frontend::Escape_59b2a0);
NFS_DIAGNOSTIC_CODE(0x0059b2a0, nfs::frontend::Escape_59b2a0);
NFS_BIND_CODE(0x0059b3b0, nfs::frontend::AddRow_59b3b0);
NFS_DIAGNOSTIC_CODE(0x0059b3b0, nfs::frontend::AddRow_59b3b0);
NFS_BIND_CODE(0x0059b710, nfs::frontend::ResetToFirst_59b710);
NFS_DIAGNOSTIC_CODE(0x0059b710, nfs::frontend::ResetToFirst_59b710);
NFS_BIND_CODE(0x0059ca80, nfs::frontend::Construct_59ca80);
NFS_DIAGNOSTIC_CODE(0x0059ca80, nfs::frontend::Construct_59ca80);

namespace nfs::frontend {
namespace {
// Embedded at GetAwayMeter+0x30; this slot stores the same word cleared
// by the meter constructor at +0x38.
struct __attribute__((may_alias)) GetawayMeterListener {
    unsigned table;
    void* registry;
    unsigned unk_08;
};
static_assert(offsetof(GetawayMeterListener, unk_08) == 8);

unsigned NFS_THISCALL StoreGetawayListenerWord(GetawayMeterListener* self,
                                               unsigned word) {
    self->unk_08 = word;
    return word;
}
}  // namespace
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0059cb60, nfs::frontend::StoreGetawayListenerWord);
NFS_DIAGNOSTIC_CODE(0x0059cb60, nfs::frontend::StoreGetawayListenerWord);
