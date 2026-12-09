#include "game/frontend/packages/fepackage.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include <bit>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str


// Construct, Destroy, Pass, Update, zFe2.obj.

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

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0059E260, 241 bytes. HUD element constructor. The base as at
// 0x59CA80 with mask +0x18 = 0x80000800 and the listener +0x30 added
// with 0x5653C0 (0x5d7930); then tables 0x8A20C4 at +0x0 and 0x8A20BC at
// +0x30 (the passing 0x8A0308 is a dead store), +0x38 cleared, the element
// 0x87C38E97 expanded (0x58bbd0), the object 0x27DDF583 of the package
// +0x10 kept at +0x3C and the object 0xEDFB6D37 (both 0x524850) at +0x40;
// when that one exists a node for it (0x466410) is appended to the ring
// +0x8 -- written through even when the pool answers null, as in the
// original. The third argument is not read. Answers self. The EH frame is
// dropped. Thiscall, three stack words, `ret 0xc`.
void* NFS_THISCALL Construct_59e260(void* self, void* owner, void* package,
                                   unsigned /*unused*/) {
    using AddFn = void* NFS_THISCALL(void*, unsigned, void*);
    using ExpandFn = void* NFS_THISCALL(void*, unsigned);
    using NodeFn = void*();
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    unsigned char* const ring = bytes + 0x8;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    At<void*>(ring, 0x0) = ring;
    At<void*>(ring, 0x4) = ring;
    At<void*>(self, 0x10) = package;
    At<unsigned>(self, 0x18) = 0x80000800u;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::CodeAt<AddFn>(0x005d7930u)(owner, CodeAddress(0x005653c0u), bytes + 0x30);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x68);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2070, 0x54);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A2070, 0x4c);
    At<unsigned>(self, 0x38) = 0;
    ::nfs::CodeAt<ExpandFn>(0x0058bbd0u)(self, 0x87c38e97u);
    At<void*>(self, 0x3c) =
        FEPackage::FindCurrentObjectByHash(static_cast<const char*>(At<void*>(self, 0x10)), 0x27ddf583u);
    void* const object =
        FEPackage::FindCurrentObjectByHash(static_cast<const char*>(At<void*>(self, 0x10)), 0xedfb6d37u);
    if (object != nullptr) {
        void* node = ::nfs::CodeAt<NodeFn>(0x00466410u)();
        if (node != nullptr) {
            At<void*>(node, 0x8) = object;
        }
        node = ::nfs::Opaque(node);
        void* const last = At<void*>(ring, 0x4);
        At<void*>(last, 0x0) = node;
        At<void*>(ring, 0x4) = node;
        At<void*>(node, 0x4) = last;
        At<void*>(node, 0x0) = ring;
    }
    At<void*>(self, 0x40) = object;
    return self;
}

}  // namespace nfs::frontend

// 0x0059FC80, 792 bytes, thiscall -- `ret 0xC`, three stack arguments, `this`
// in ecx (`mov esi,ecx` at 0x0059FC9D, before anything is written), and `this`
// comes back in eax (`mov eax,esi` at 0x0059FF86).
//
// The constructor of one of the HUD parts. Its only caller is 0x005A6600, the
// factory that builds them by index: it takes 0xD8 bytes off 0x00652AD0, marks
// the frame with index 0x14 and calls here with three words -- `push ebp;
// push ecx; push edi` at 0x005A6A9B. The object size the factory asks for and
// the last field this writes (+0xD4) agree, which is what says the layout below
// is the whole of it.
//
// Subsystem: frontend. Not a routing verdict -- the two bodies the same factory
// builds either side of this one are 0x0059D500, whose strings are 'TRACK_MAP'
// and 'MINIMAP_NORTH_INDICATOR', and 0x005A0EF0, whose strings are 'RPM_fill'
// and '3rdPersonSpeedUnits'. Everything this one reaches by name goes through
// the screen-name lookups in frontend/nodewalk.cpp and
// frontend/screenselect.cpp.
//
// The third stack argument is never read. That is the original's own shape, not
// a gap in the reading: `ret 0xC` says three words and the body touches only
// [esp+0x18] and [esp+0x24] of the incoming frame, which are the first two.
// It is declared here so that the word count on the stack is the original's.
//
// The head of the body is three constructors MSVC expanded into one another,
// which is why three different vtables land in +0x00 and +0x30 in turn:
// 0x008A1E80 then 0x008A2468 at +0x00, and 0x00890970 then 0x008A0320 then
// 0x008A2428 at +0x30. The subobject at +0x30 registers itself with the first
// argument through the sorted map at 0x005D7930, under the key 0x00565510 --
// an address in .text, which is how that map is keyed.
//
// Note that +0x48 is left alone where +0x3C, +0x40, +0x44, +0x4C and +0x50 are
// all cleared. That is the original: there is no store to it anywhere in the
// body.
//
// The two list appends at 0x0059FDA8 and 0x0059FDDC are the same three lines
// MSVC expanded twice: a node off the slot pool, the value into its +0x08, and
// the node spliced in before the head at +0x08. Both keep the splice on the
// path where the pool answered nothing -- the original writes through the null
// node there, and so does this.
//
// The frame carries an SEH registration (0x0059FC80 and 0x0059FF8B) with the
// try level moved to 1 once the subobject at +0x30 is alive. The module is
// built -fno-exceptions; neither the registration nor the unwind is reproduced.

namespace nfs::stl {
// stl/sortedmap.cpp
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl

namespace nfs::sweep22 {
// frontend/checkgivenlevel.cpp
void* NFS_THISCALL ExpandRecord_58bbd0(void* self, unsigned key);
}  // namespace nfs::sweep22


namespace nfs::frontend {
// frontend/nodewalk.cpp
void* SelectByName(const char* name, const void* key);
}  // namespace nfs::frontend

namespace nfs::frontend {

// frontend/screenselect.cpp
void* SelectNodeOfKind2_5251e0(const char* screen, const void* key);

namespace {
// The circular list at +0x08: a node is {next, previous, value} and a new one
// goes in just before the head.
void AppendValue(void* head, void* value) {
    // 0x0059FDA8 and 0x0059FDDC. The slot is guarded once, for the value at
    // +0x08 (`cmp eax,ebx; je 0x59FDB6`), and the four link writes that
    // follow are made through it whether or not it came back -- the failed
    // path arrives at 0x0059FDC0 with `xor eax,eax` behind it and writes
    // through the zero. The guard is what makes that zero visible to GCC, so
    // the pointer is carried past it opaquely: written plainly, the compiler
    // is entitled to fold the whole path away.
    void* const node = ::nfs::memory::PooledListNodes::Allocate();
    if (node != nullptr) {
        At<void*>(node, 0x08) = value;
    }
    void* const linked = ::nfs::Opaque(node);
    void* const last = At<void*>(head, 0x04);
    At<void*>(last, 0x00) = linked;
    At<void*>(head, 0x04) = linked;
    At<void*>(linked, 0x04) = last;
    At<void*>(linked, 0x00) = head;
}

// The key of a node, handed to the lookups as the pointer they take.
const void* Key(unsigned hash) { return reinterpret_cast<const void*>(hash); }

}  // namespace

void* NFS_THISCALL Construct_59fc80(void* self, void* owner, const char* screen,
                                    void* unused) {
    static_cast<void>(unused);

    void* const head = static_cast<unsigned char*>(self) + 0x08;

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    At<const char*>(self, 0x10) = screen;
    At<unsigned>(self, 0x18) = 0x00100000u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned char>(self, 0x28) = 0u;

    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::stl::SortedInsert8(owner, CodeAddress(0x00565510u),
                              static_cast<unsigned char*>(self) + 0x30);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x80);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A23F8, 0x70);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A23F8, 0x30);
    At<unsigned char>(self, 0x38) = 0u;
    At<unsigned char>(self, 0x39) = 0u;
    At<unsigned>(self, 0x3c) = 0u;
    At<unsigned>(self, 0x40) = 0u;
    At<unsigned>(self, 0x44) = 0u;
    At<unsigned>(self, 0x4c) = 0u;
    At<unsigned>(self, 0x50) = 0u;
    At<unsigned>(self, 0x54) = 0x42700000u;  // 60.0f
    At<unsigned>(self, 0x58) = 0u;
    At<unsigned>(self, 0x5c) = 0u;
    At<unsigned>(self, 0x60) = 0u;
    At<unsigned>(self, 0x64) = 0u;
    At<unsigned char>(self, 0x68) = 0u;
    At<unsigned>(self, 0x6c) = 0u;

    // Six records, six calls, written out the way the original writes them:
    // a loop here would be one call site where the image has six.
    At<void*>(self, 0x70) = ::nfs::sweep22::ExpandRecord_58bbd0(self, 0xde89e070u);
    At<void*>(self, 0x74) = ::nfs::sweep22::ExpandRecord_58bbd0(self, 0x7b422ba3u);
    At<void*>(self, 0x78) = ::nfs::sweep22::ExpandRecord_58bbd0(self, 0xe0b1430bu);
    At<void*>(self, 0x7c) = ::nfs::sweep22::ExpandRecord_58bbd0(self, 0x8674e6d4u);
    At<void*>(self, 0x80) = ::nfs::sweep22::ExpandRecord_58bbd0(self, 0x84a226ecu);
    At<void*>(self, 0x84) = ::nfs::sweep22::ExpandRecord_58bbd0(self, 0x6a144066u);

    // Two nodes of kind 2 go on the list itself rather than into a field.
    void* const first =
        ::nfs::frontend::SelectNodeOfKind2_5251e0(screen, Key(0x3c165f39u));
    if (first != nullptr) {
        AppendValue(head, first);
    }
    void* const second =
        ::nfs::frontend::SelectNodeOfKind2_5251e0(screen, Key(0xbee44775u));
    if (second != nullptr) {
        AppendValue(head, second);
    }

    At<void*>(self, 0x88) = ::nfs::frontend::SelectByName(screen, Key(0xfc39cb0au));
    At<void*>(self, 0x8c) = ::nfs::frontend::SelectByName(screen, Key(0xbee44775u));
    At<void*>(self, 0x90) = ::nfs::frontend::SelectByName(screen, Key(0x814918cau));
    At<void*>(self, 0x94) = ::nfs::frontend::SelectByName(screen, Key(0xa16f9f1eu));
    At<void*>(self, 0x98) = ::nfs::frontend::SelectByName(screen, Key(0x5fa70d4cu));
    At<void*>(self, 0x9c) = ::nfs::frontend::SelectByName(screen, Key(0x875e92ebu));
    At<void*>(self, 0xa0) = ::nfs::frontend::SelectByName(screen, Key(0xe0e0169bu));
    At<void*>(self, 0xa4) = ::nfs::frontend::SelectByName(screen, Key(0x8eeebd33u));
    At<void*>(self, 0xa8) = ::nfs::frontend::SelectByName(screen, Key(0x47a4e2a9u));
    At<void*>(self, 0xac) = ::nfs::frontend::SelectByName(screen, Key(0x8e3653a6u));
    At<void*>(self, 0xb0) = ::nfs::frontend::SelectByName(screen, Key(0x30f39a6fu));
    At<void*>(self, 0xb4) = ::nfs::frontend::SelectByName(screen, Key(0xcf817638u));
    At<void*>(self, 0xb8) = ::nfs::frontend::SelectByName(screen, Key(0x8c20a763u));
    At<void*>(self, 0xbc) = ::nfs::frontend::SelectByName(screen, Key(0x5c2a4f20u));

    // Six of those nodes carry a value two steps in, and the object keeps a
    // copy of it: +0xA0..+0xB4 into +0xC0..+0xD4.
    At<void*>(self, 0xc0) = At<void*>(At<void*>(At<void*>(self, 0xa0), 0x2c), 0x38);
    At<void*>(self, 0xc4) = At<void*>(At<void*>(At<void*>(self, 0xa4), 0x2c), 0x38);
    At<void*>(self, 0xc8) = At<void*>(At<void*>(At<void*>(self, 0xa8), 0x2c), 0x38);
    At<void*>(self, 0xcc) = At<void*>(At<void*>(At<void*>(self, 0xac), 0x2c), 0x38);
    At<void*>(self, 0xd0) = At<void*>(At<void*>(At<void*>(self, 0xb0), 0x2c), 0x38);
    At<void*>(self, 0xd4) = At<void*>(At<void*>(At<void*>(self, 0xb4), 0x2c), 0x38);

    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005A4770, 66 bytes. Passes the argument to the object held at
// 0x0091CF54, when there is one (0x005A3400, thiscall, `ret 0x4`), and
// answers what it answers, 0 without the object. The original keeps an
// SEH frame (state 0, handler 0x00873712) around the call; it only acts
// on an exception, which the game does not raise here. Cdecl, bare `ret`.
using Pass5a4770Fn = int NFS_THISCALL(void* self, unsigned value);

int Pass_5a4770(unsigned value) {
    void* const object = NFS_OBJ(bss_0091CF54);
    if (object == nullptr) {
        return 0;
    }
    return ::nfs::CodeAt<Pass5a4770Fn>(0x005a3400u)(object, value);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// 0x00652B00: a five-byte `jmp 0x7C7250` onto the CRT free; the original
// calls it cdecl with one word and clears it itself.
using FreeFn = void* (void* block);

}  // namespace


}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059e260, nfs::frontend::Construct_59e260);
NFS_DIAGNOSTIC_CODE(0x0059e260, nfs::frontend::Construct_59e260);
NFS_BIND_CODE(0x0059fc80, nfs::frontend::Construct_59fc80);
NFS_DIAGNOSTIC_CODE(0x0059fc80, nfs::frontend::Construct_59fc80);
NFS_BIND_CODE(0x005a4770, nfs::frontend::Pass_5a4770);
NFS_DIAGNOSTIC_CODE(0x005a4770, nfs::frontend::Pass_5a4770);
