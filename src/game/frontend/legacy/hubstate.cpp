#include "game/frontend/legacy/feimpounddata.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL AnyFree_56ed10(void* self);
bool NFS_THISCALL AnyFree_56ed30(void* self);
bool RaiseNodeBit_56aec0(int mode);
unsigned PickRecord_56ada0(int mode);
void NFS_THISCALL RefreshImpoundState_7a34f0(void* self);
}  // namespace nfs::frontend



// Three bodies that ask the front end's hub -- the object whose pointer lives
// at 0x0091CF90 -- what state it is in, and act on the answer.
//
//   0x00597CF0  which of the four record kinds a mode should be read from
//   0x007A7440  whether another slot can still be taken
//   0x007AD730  open a name-entry field over a record
//
// The hub is read as `[0x0091CF90]` and its state as `+0x10` of that, and the
// original re-reads both at every use rather than keeping either in a
// register. That is transcribed as written: between two of those reads it
// makes calls, and a call is free to have moved them.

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

// The hub's state block, `[[0x0091CF90] + 0x10]`, and the slot table that
// begins 0x414 into it.
void* State() { return At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10); }
void* SlotTable() { return static_cast<unsigned char*>(State()) + 0x414; }


}  // namespace

// 0x00597CF0 -- cdecl, one word, bare `ret`.
//
// Four answers, and the order of the tests is the whole of the body:
//
//   0  the mode is one the watcher at 0x0058EE30 owns outright;
//   1  the hub is in the state bit 0 of its word at +0x12C names, the mode is
//      zero, the state block does not carry bit 5 of its byte at +0xAC, and
//      the hub does carry bit 17 of that same word at +0x12C;
//   2  the node walker at 0x0056AEC0 claims it;
//   otherwise whatever 0x0056ADA0 picks.
//
// The word at +0x12C is read twice by the original, once as a byte for bit 0
// and once as a word for bit 17. Nothing between the two reads can change it,
// so it is read once here; a byte access and a word access at one address
// would be two types at one place, which is the thing `make types` is for.
unsigned PickRecordKind_597cf0(int mode) {
    if (::nfs::CodeAt<unsigned char(int)>(0x0058ee30u)(mode) != 0) {
        return 0u;
    }

    void* const hub = NFS_OBJ(bss_0091CF90, .field_00);
    const unsigned standing = At<unsigned>(hub, 0x12c);
    if ((standing & 1u) != 0u && mode == 0) {
        if (((At<unsigned>(At<void*>(hub, 0x10), 0xac) >> 5) & 1u) == 0u) {
            if (((standing >> 0x11) & 1u) != 0u) {
                return 1u;
            }
        }
    }

    if (::nfs::Named<bool(int)>(&::nfs::frontend::RaiseNodeBit_56aec0)(mode)) {
        return 2u;
    }
    return ::nfs::Named<unsigned(int)>(&::nfs::frontend::PickRecord_56ada0)(mode);
}

// 0x007A7440 -- cdecl, no arguments, bare `ret`, answer in al.
//
// Three questions of the slot table, all of them thiscall on the table itself
// and all three ours already. The count has to be under twenty, the table has
// to hold a free record, and its head has to be something other than -1. The
// original writes `xor al,al` for both of the first two refusals and `setne
// al` for the last, so only the low byte carries the answer.
bool CanTakeSlot_7a7440() {
    if (static_cast<const FEPlayerCarDB*>(SlotTable())->CountCustomCars() >=
        0x14) {
        return false;
    }
    if (!::nfs::Named<bool NFS_THISCALL(void*)>(&::nfs::frontend::AnyFree_56ed30)(SlotTable())) {
        return false;
    }
    return ::nfs::Named<bool NFS_THISCALL(void*)>(&::nfs::frontend::AnyFree_56ed10)(SlotTable());
}

// 0x007AD730 -- this in ecx, one word on the stack, `ret 4`.
//
// The record goes into +0x8, and the slot table hands back the cursor that
// belongs to the record's own index -- the byte at +0x11 of it -- which goes
// into +0x4. What happens next is chosen by three separate flag bytes in the
// block at 0x009B9E70, and the two arms differ in which of the cursor's two
// bytes gets the letter from 0x009B9E74:
//
//   0x009B9E78 set   both +0x2 and +0x3 take it, the cursor is entered with
//                    the state 2, and the field's mode at +0xC becomes 2;
//   otherwise, and only if the word at 0x009B9E70 is not zero: +0x3 takes the
//                    low byte of that word, +0x2 takes the letter, and the
//                    mode becomes 1.
//
// Then, while 0x009B9E7B is set, the cursor is stepped until it answers true.
// The original spells that as a `je` back onto the reload of +0x4, so the
// pointer is fetched afresh on every turn of the loop.
void NFS_THISCALL OpenNameEntry_7ad730(void* self, void* record) {
    At<void*>(self, 0x8) = record;

    void* const cursor = ::nfs::CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x0056f120u)(SlotTable(), At<unsigned char>(record, 0x11));
    At<void*>(self, 0x4) = cursor;

    if (NFS_OBJ(bss_009B9E78) != 0u) {
        At<unsigned char>(cursor, 0x2) = Global<unsigned char>(NFS_AT(bss_009B9E74));
        At<unsigned char>(At<void*>(self, 0x4), 0x3) =
            Global<unsigned char>(NFS_AT(bss_009B9E74));
        ::nfs::frontend::FEImpoundData::Enter(
            static_cast<FEImpoundData*>(static_cast<void*>(
                static_cast<unsigned char*>(At<void*>(self, 0x4)) + 2)), 2u);
        At<unsigned>(self, 0xc) = 2u;
    } else if (NFS_OBJ(bss_009B9E70) != 0u) {
        At<unsigned char>(cursor, 0x3) =
            static_cast<unsigned char>(NFS_OBJ(bss_009B9E70));
        At<unsigned char>(At<void*>(self, 0x4), 0x2) =
            Global<unsigned char>(NFS_AT(bss_009B9E74));
        At<unsigned>(self, 0xc) = 1u;
    }

    if (NFS_OBJ(bss_009B9E7B) != 0u) {
        while (!::nfs::frontend::FEImpoundData::StepTransition(
            static_cast<FEImpoundData*>(static_cast<void*>(
                static_cast<unsigned char*>(At<void*>(self, 0x4)) + 2)))) {
        }
    }

    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::RefreshImpoundState_7a34f0)(self);
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x00597cf0, nfs::frontend::PickRecordKind_597cf0);
NFS_DIAGNOSTIC_CODE(0x00597cf0, nfs::frontend::PickRecordKind_597cf0);
NFS_BIND_CODE(0x007a7440, nfs::frontend::CanTakeSlot_7a7440);
NFS_DIAGNOSTIC_CODE(0x007a7440, nfs::frontend::CanTakeSlot_7a7440);
NFS_BIND_CODE(0x007ad730, nfs::frontend::OpenNameEntry_7ad730);
NFS_DIAGNOSTIC_CODE(0x007ad730, nfs::frontend::OpenNameEntry_7ad730);
