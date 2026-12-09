#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/info_screen.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/iconscroller.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL RetireNode_592750(void* self, void* node);
void SetField24_515b90(void* object, unsigned value);
void SetNamedValue_571f30(const char* name, unsigned value);
void SetPair38_5155e0(void* self, unsigned first, unsigned second);
void* NFS_THISCALL Construct_569cf0(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::sweep08 {
void NFS_THISCALL Scrollerina_CountListIndices(void* self);
void* NFS_THISCALL WalkToEnd_586730(void* self);
}  // namespace nfs::sweep08
namespace nfs::sweep22 {
void NFS_THISCALL ClearThenMark_586b80(void* self);
}  // namespace nfs::sweep22


// AddRow, Check, Close, Commit and others, zFe2.obj.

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


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using HeldFn_58aa90 = unsigned char(unsigned owner, unsigned code,
                                    unsigned filter);

}  // namespace

// 0x0058AA90, 21 bytes. With bit 1 of the first word, tail-jumps into
// 0x0058A680 with all three words; otherwise answers al = 0 (the caller
// 0x007BB01C reads al only). Cdecl, `ret`.
unsigned char Held_58aa90(unsigned owner, unsigned code, unsigned filter) {
    if ((owner & 0x2u) == 0) {
        return 0;
    }
    return ::nfs::CodeAt<HeldFn_58aa90>(0x0058a680u)(owner, code, filter);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0058ADB0, 31 bytes. When 0x00576AD0 (cdecl, one word, answer in al)
// accepts `key`, answers whether the byte at [0x008F8718] is nonzero;
// otherwise answers 1. cdecl, one word, bare `ret`.
using Test58adb0Fn = bool(unsigned key);

bool Check_58adb0(unsigned key) {
    if (::nfs::CodeAt<Test58adb0Fn>(0x00576ad0u)(key)) {
        return Global<unsigned char>(NFS_AT(data_008F8718)) != 0;
    }
    return true;
}

}  // namespace nfs::frontend

namespace nfs::frontend {


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0058DA80, 92 bytes. Pushes a copy of a 0x128-byte screen state: the
// name gets handler 0x0058DA20 through 0x00571F30 (cdecl), the third
// argument lands at +0x124 of the source, a new 0x128-byte block
// (0x00652AD0) is constructed by 0x00569CF0 (thiscall) and then overwritten
// by the whole source, 0x4A dwords, even when the allocation failed; then
// 0x005257F0 (thiscall, `ret 0x10`) on the object at 0x0091CADC queues it
// under the name. cdecl, bare `ret`, answers zero.
using Construct58da80Fn = void* NFS_THISCALL(void* self);
using Open58da80Fn = void NFS_THISCALL(void* self, const char* name,
                                       void* state, unsigned third,
                                       unsigned fourth);

int PushState_58da80(void* source, const char* name, unsigned value) {
    SetNamedValue_571f30(name, reinterpret_cast<unsigned>(&InfoScreen::Create));
    At<unsigned>(source, 0x124) = value;
    void* state = ::nfs::memory::runtime::Allocate(0x128u);
    if (state != nullptr) {
        state = ::nfs::Named<Construct58da80Fn>(&::nfs::frontend::Construct_569cf0)(state);
    }
    ::nfs::CopyWords(state, source, 0x4au);
    ::nfs::frontend::ScreenPackageStack::PushAs<Open58da80Fn>(NFS_OBJ(publishedFrontendController),
                                             name, state, 0u, 0u);
    return 0;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

}  // namespace

// 0x0058E940, 124 bytes. Creates a menu screen: 0x4C bytes from
// 0x652ad0, the base (0x586290) with the argument, the table 0x8A0F3C,
// the word [0x925b14] at +0x2C, clear +0x30 and byte +0x34. Answers the
// screen, or 0 when allocation failed. Cdecl, bare `ret`.
void* Create_58e940(void* argument) {
    using AllocateFn = void*(unsigned);
    using BaseFn = void NFS_THISCALL(void*, void*);
    void* const self = ::nfs::memory::runtime::Allocate(0x4c);
    if (self == nullptr) {
        return nullptr;
    }
    ::nfs::CodeAt<BaseFn>(0x00586290u)(self, argument);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A0F30, 0xc);
    At<unsigned>(self, 0x2c) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    At<unsigned>(self, 0x30) = 0;
    At<unsigned char>(self, 0x34) = 0;
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0058FFA0, 186 bytes. With the argument 1 and a car database held at
// +0x14: the car record of the handle in the slot +0x18 (0x18-byte slots
// from +0x30) is found in the database +0x414 (0x56ecc0, the database
// again in ecx), its name (0x581bf0) copied to +0x470 (bStrCpy), and its
// 0x198-byte customisation (index byte +0x10, none above 0x4B) copied word
// by word into a fresh heap block (0x465a70 with 0x47) at +0x46C, else
// +0x46C cleared. The database is then destroyed (0x57f8c0), freed
// (0x652b00) and +0x14 cleared. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Commit_58ffa0(void* self, int kind) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using NameFn = const char* NFS_THISCALL(void*);
    using CopyFn = char*(char*, const char*);
    using HeapAllocFn = void*(unsigned, unsigned);
    using ReleaseFn = void* (void*);
    if (kind != 1) {
        return;
    }
    unsigned char* const owner = At<unsigned char*>(self, 0x14);
    if (owner == nullptr) {
        return;
    }
    unsigned char* const database = owner + 0x414;
    const unsigned slot = At<unsigned>(self, 0x18);
    void* const car = CodeAt<RecordFn>(0x0056ecc0u)(
        database, At<unsigned>(self, (slot + 2) * 0x18));
    const unsigned char index = At<unsigned char>(car, 0x10);
    const unsigned* source = nullptr;
    if (index <= 0x4b) {
        source = reinterpret_cast<const unsigned*>(
            database + index * 0x198u + 0xfa0);
    }
    CodeAt<CopyFn>(0x00460c70u)(
        static_cast<char*>(self) + 0x470, ::nfs::CodeAt<NameFn>(0x00581bf0u)(car));
    if (source != nullptr) {
        unsigned* const copy = static_cast<unsigned*>(
            ::nfs::Named<HeapAllocFn>(&::nfs::memory::HeapAlloc)(0x198, 0x47));
        At<unsigned*>(self, 0x46c) = copy;
        ::nfs::CopyWords(copy, source, 0x66);
    } else {
        At<unsigned*>(self, 0x46c) = nullptr;
    }
    void* const held = At<void*>(self, 0x14);
    if (held != nullptr) {
        ::nfs::attrib::UserProfile::Release(static_cast<::nfs::attrib::UserProfile*>(held));
    }
    At<void*>(self, 0x14) = nullptr;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00592310, 125 bytes. Adds a row for a non-null argument: a 0x18-byte
// block (0x652ad0) is built by 0x52c360 with the argument and 0 and handed
// to 0x5868e0 (a failed allocation hands null); answers the row, or 0 for
// a null argument. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL AddRow_592310(void* self, const void* argument) {
    using AllocateFn = void*(unsigned);
    using BuildFn = void* NFS_THISCALL(void*, const void*, const void*);
    using PushFn = void NFS_THISCALL(void*, void*);
    if (argument == nullptr) {
        return nullptr;
    }
    void* const block = ::nfs::memory::runtime::Allocate(0x18);
    void* row = nullptr;
    if (block != nullptr) {
        row = ::nfs::CodeAt<BuildFn>(0x0052c360u)(block, argument, nullptr);
    }
    ::nfs::CodeAt<PushFn>(0x005868e0u)(self, row);
    return row;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x00592390, 128 bytes. The same with the empty string 0x890978 first and
// the argument second to 0x52c360. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL AddRow_592390(void* self, const void* argument) {
    using AllocateFn = void*(unsigned);
    using BuildFn = void* NFS_THISCALL(void*, const void*, const void*);
    using PushFn = void NFS_THISCALL(void*, void*);
    if (argument == nullptr) {
        return nullptr;
    }
    void* const block = ::nfs::memory::runtime::Allocate(0x18);
    void* row = nullptr;
    if (block != nullptr) {
        row = ::nfs::CodeAt<BuildFn>(0x0052c360u)(block, ImageText(NFS_AT(sharedZeroSentinel)),
                                           argument);
    }
    ::nfs::CodeAt<PushFn>(0x005868e0u)(self, row);
    return row;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

}  // namespace

// 0x00592A60, 125 bytes. Removes a slot: a null slot or an empty ring at
// +0x10 answers 0. Otherwise the slot is walked to its end (0x586730),
// retired (0x592750), unlinked by its words +0x4 and +0x8, the indices are
// recounted (0x586c10) and marked (0x586b80), the scroll bar +0x34 updated
// as in 0x5929D0 when byte +0xA0 is set, slot +0x4 of the table called,
// and the slot answered. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Remove_592a60(void* self, void* slot) {
    using WalkFn = void* NFS_THISCALL(void*);
    using RetireFn = void NFS_THISCALL(void*, void*);
    using CountFn = void NFS_THISCALL(void*);
    using IndexFn = int NFS_THISCALL(void*, void*);
    using RefreshFn = void NFS_THISCALL(void*);
    unsigned char* const ring = static_cast<unsigned char*>(self) + 0x10;
    if (slot == nullptr || At<unsigned char*>(self, 0x10) == ring) {
        return nullptr;
    }
    ::nfs::Named<WalkFn>(&::nfs::sweep08::WalkToEnd_586730)(slot);
    ::nfs::Named<RetireFn>(&::nfs::frontend::RetireNode_592750)(self, slot);
    unsigned char* const previous = At<unsigned char*>(slot, 0x8);
    unsigned char* const next = At<unsigned char*>(slot, 0x4);
    At<unsigned char*>(previous, 0x0) = next;
    At<unsigned char*>(next, 0x4) = previous;
    ::nfs::Named<CountFn>(&::nfs::sweep08::Scrollerina_CountListIndices)(self);
    ::nfs::Named<CountFn>(&::nfs::sweep22::ClearThenMark_586b80)(self);
    if (At<unsigned char>(self, 0xa0) != 0) {
        const int index =
            ::nfs::CodeAt<IndexFn>(0x00586ca0u)(self, At<void*>(self, 0x24));
        reinterpret_cast<::nfs::frontend::FEScrollBar*>(static_cast<char*>(self) + 0x34)->Update(
            At<int>(self, 0x18), At<int>(self, 0x1c), At<int>(self, 0x20), index);
    }
    Slot<RefreshFn>(self, 0x4)(self);
    return slot;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00592BC0, 196 bytes. Fills the view with half of +0xC0 (signed, the
// bound re-read every step) image rows: each a 0x4C-byte block (0x652ad0)
// with the table 0x8A1590, hash 0x43B6310F at +0xC, the scales +0x34..+0x40
// at 1.0 and flags +0x21, +0x44 set; slot +0x8 of the table adds it and a
// non-null answer gets the hash as its texture (0x515b90). A failed
// allocation is handed on as null, as the original does. Then +0x2C is set
// to the head +0x8 less 4, or 0. Thiscall, no stack words, bare ret.


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00592E70, 146 bytes. Resets the rows: every row of the ring at +0x4
// (links at +0x4 of the row) gets its pair +0x24/+0x28 applied to its
// object +0x10 (0x5155e0) and the object placed at 0x492A2890 both ways
// (0x524cc0); then every row is unlinked and destroyed by slot 0 of its
// table with 1. Finally +0x24 is set to 1 and +0xE0 cleared. The null
// tests on the lea results (0x00592E86, 0x00592EDD) are kept.
// Thiscall, no stack words, bare ret.


}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058aa90, nfs::frontend::Held_58aa90);
NFS_DIAGNOSTIC_CODE(0x0058aa90, nfs::frontend::Held_58aa90);
NFS_BIND_CODE(0x0058ADB0, nfs::frontend::Check_58adb0);
NFS_DIAGNOSTIC_CODE(0x0058ADB0, nfs::frontend::Check_58adb0);
NFS_BIND_CODE(0x0058da80, nfs::frontend::PushState_58da80);
NFS_DIAGNOSTIC_CODE(0x0058da80, nfs::frontend::PushState_58da80);
NFS_BIND_CODE(0x0058e940, nfs::frontend::Create_58e940);
NFS_DIAGNOSTIC_CODE(0x0058e940, nfs::frontend::Create_58e940);
NFS_BIND_CODE(0x0058ffa0, nfs::frontend::Commit_58ffa0);
NFS_DIAGNOSTIC_CODE(0x0058ffa0, nfs::frontend::Commit_58ffa0);
NFS_BIND_CODE(0x00592310, nfs::frontend::AddRow_592310);
NFS_DIAGNOSTIC_CODE(0x00592310, nfs::frontend::AddRow_592310);
NFS_BIND_CODE(0x00592390, nfs::frontend::AddRow_592390);
NFS_DIAGNOSTIC_CODE(0x00592390, nfs::frontend::AddRow_592390);
NFS_BIND_CODE(0x00592a60, nfs::frontend::Remove_592a60);
NFS_DIAGNOSTIC_CODE(0x00592a60, nfs::frontend::Remove_592a60);
