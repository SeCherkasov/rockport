#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/roads/wroadnav.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::message {
unsigned* VehicleParams_TypeName(unsigned* out);
}  // namespace nfs::message
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Two bodies that live on either side of the same table.
//
// The game keeps its physics parameter blocks in a sorted map of eight-byte
// pairs, and the key of that map is not a name but the ADDRESS of the block
// class's TypeName function -- 0x004039D0, 0x004040E0, 0x004040F0 and their
// neighbours.  MSVC took the address of a member function that is the same for
// every instance of a class and used it as the class's identity; the map is
// looked up with 0x005D59F0, ours as nfs::stl::SortedFindValue8.
//
// 0x004105E0 builds the descriptor that names one such block, and 0x0076F3D0
// is a consumer that pulls two of them out of one object's map.  Neither is a
// reader in the sense readers.cpp uses the word: they never touch a record or
// a collection directly, they only carry the identity of one around.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A real vtable: the object's first word is the table, and the slot is read
// out of it.  Two dereferences, so the object goes in ecx -- the distinction
// docs/RULES.md draws between a vtable and a flat table of pointers.
inline void* VtableSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<void**>(table + offset);
}

}  // namespace

// --------------------------------------------------------------- 0x004105E0
//
// thiscall, eight stack arguments, `ret 0x20`.
//
// The operand of `ret` says eight words, and the call site at 0x005F6532
// agrees once the one push that is not an argument is taken out of the count:
// of the nine pushes between 0x005F64E1 and 0x005F652D, the `push edi` at
// 0x005F64F1 is the argument of the cdecl HashString at 0x005F6522 and is
// cleaned by the `add esp,0x4` right after it.  The other eight are ours.
//
// The body is a constructor and nothing else -- no branch, no call except the
// first, and `mov eax,esi` before the return, which is how MSVC hands `this`
// back out of one.  It writes ten fields:
//
//   +0x00  whatever VehicleParams::TypeName leaves there.  The function at
//          0x004040F0 is ours already, as nfs::message::VehicleParams_TypeName,
//          and it takes the storage to fill as its one cdecl argument and
//          answers with it; the answer is dropped here, the store is the point.
//          Because it is ours, the call is CodeAt and not OriginalAt: the
//          address holds our body now, and OriginalAt on a replaced address
//          reaches back into this module rather than into the game.
//   +0x04  0xA6B47FAC.  The hash dictionary built by `make hashes` reads this
//          one as "BASE"; it is the only name in the image that hashes to it,
//          and the block above the vehicle parameter tables is named that way.
//          It is carried as a number regardless -- what the word means to the
//          code downstream is not proven here.
//   +0x08  the object's own address.  Not a mistake and not a vtable: the
//          original writes `mov [esi+0x8],esi` outright.
//   +0x10..+0x2C  the eight arguments, in an order that is not their order.
//
// The scrambled order is MSVC scheduling three loads against seven stores and
// nothing more; the mapping below is read straight off the frame.  After the
// two pushes at entry, an incoming argument N sits at [esp+0xC+4*N], so
// [esp+0x10] is argument 1 and [esp+0x28] is argument 7.
//
// +0x0C is not written at all.
//
// Every argument is copied as a word and none is read, so all eight are typed
// as words here.  At the one call site read in full they are: the caller's own
// object, 4, a string hash, two addresses of frame buffers, and three zeros --
// but the other three callers are not read, and widening any of them to a
// pointer would be a claim this body does not make.
void* NFS_THISCALL InitParamsSpec_4105e0(void* self, unsigned owner,
                                         unsigned first, unsigned second,
                                         unsigned third, unsigned fourth,
                                         unsigned fifth, unsigned sixth,
                                         unsigned seventh) {
    using TypeNameFn = unsigned*(unsigned* storage);
    ::nfs::Named<TypeNameFn>(&::nfs::message::VehicleParams_TypeName)(static_cast<unsigned*>(self));

    At<unsigned>(self, 0x04) = 0xa6b47facu;
    At<unsigned>(self, 0x08) = reinterpret_cast<unsigned>(self);
    At<unsigned>(self, 0x10) = first;
    At<unsigned>(self, 0x14) = second;
    At<unsigned>(self, 0x18) = third;
    At<unsigned>(self, 0x1c) = fourth;
    At<unsigned>(self, 0x20) = sixth;
    At<unsigned>(self, 0x24) = owner;
    At<unsigned>(self, 0x28) = seventh;
    At<unsigned>(self, 0x2c) = fifth;
    return self;
}

// --------------------------------------------------------------- 0x0076F3D0
//
// thiscall, no stack arguments, bare `ret`.  Returns nothing: the last thing
// it does is `fstp`, which pops, and none of its three callers reads eax after
// the call -- 0x0076F48A returns immediately, 0x00774281 overwrites eax with a
// `lea`, 0x005FDA18 overwrites ecx and calls on.
//
// The field at +0x88 is recomputed from scratch every time.  It starts at
// 0x3F800000, and the store happens BEFORE the guard on +0x84: the original
// puts it between the `test eax,eax` and the `je`, so an object with no source
// still comes out of here with the default in place.  Getting that order wrong
// would leave the field untouched on the path that most needs it.
//
// "Factor" in the name is the default and nothing more.  1.0f as a starting
// value and a later `+= 2.0f` is all this body says about what the number is
// for; the name carries the address so that nothing has to be assumed.
//
// Two lookups, both in the map described at the top of this file:
//
//   0x004039D0 -- if the block is there, slot +0x10 of its vtable is asked for
//      a value through an out-pointer into this frame, and that value replaces
//      the default.  The out slot is left uninitialised here because it is
//      left uninitialised there; the callee fills it or the store below is
//      meaningless either way.
//   0x004040E0 -- only reached when the session is a drag race.  Slot +0x44 is
//      asked for a pointer and its first word compared against the global at
//      0x0092C4F0; equal, and 2.0f is added.
//
// RaceParameters::RaceType (0x005FAA20) supplies the packed or named type.
// Type 2 is a drag race.
//
// The first word of the answer from slot +0x44 is read without a guard,
// exactly as the original reads it.  The null it would fault on comes out of
// an opaque call rather than off a branch, so GCC cannot prove it and there is
// nothing here for nfs::Opaque to defend.
//
// +0x88 is written twice as a word and read once as a float, which is the pair
// `make types` exists to find.  Both word stores go through StoreWord.
void NFS_THISCALL WRoadNav_DetermineVehicleHalfWidth(void* self) {
    auto* const nav = static_cast<::nfs::world::WRoadNav*>(self);
    ::nfs::StoreWord(self, 0x88, 0x3f800000u);

    if (At<void*>(self, 0x84) == nullptr) {
        return;
    }

    using FindFn = void* NFS_THISCALL(void* map, unsigned key);
    using ReadThroughFn = void NFS_THISCALL(void* block, unsigned* out);

    void* const source = At<void*>(At<void*>(At<void*>(self, 0x84), 0x34), 0x04);
    void* const scaled =
        ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(source, CodeAddress(0x004039d0u));
    if (scaled != nullptr) {
        // The callee writes through this pointer more than the one word we
        // read back. The original reserves twelve bytes for it -- `sub
        // esp,0xc` at 0x0076F3D0, handed over as `lea ecx,[esp+0x4]` at
        // 0x0076F404, which is the whole of its frame up to the return
        // address -- and then takes only the first word at 0x0076F40E. A
        // single `unsigned` here is two words short: the callee walks on
        // over the saved registers and the return address behind it.
        unsigned answer[3];
        reinterpret_cast<ReadThroughFn*>(VtableSlot(scaled, 0x10))(scaled,
                                                                   answer);
        ::nfs::StoreWord(self, 0x88, answer[0]);
    }

    void* const session = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (session == nullptr) {
        return;
    }
    void* const record = At<void*>(session, 0x1968);
    if (record == nullptr) {
        return;
    }

    if (static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(record)->RaceType()) != 2) {
        return;
    }

    // Re-read, as the original does: it loads [esi+0x84] a second time at
    // 0x0076F435 rather than keeping the first.
    void* const again = At<void*>(At<void*>(At<void*>(self, 0x84), 0x34), 0x04);
    void* const bonus = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(again,
        CodeAddress(0x004040e0u));
    if (bonus == nullptr) {
        return;
    }

    using QueryFn = void* NFS_THISCALL(void* block);
    void* const answer =
        reinterpret_cast<QueryFn*>(VtableSlot(bonus, 0x44))(bonus);
    if (Global<unsigned>(NFS_AT(bss_0092C4F0)) != At<unsigned>(answer, 0x00)) {
        return;
    }

    // The addend is read out of the image where the original reads it, rather
    // than written as a literal of ours: same four bytes, same cell.
    nav->field_88 = nav->field_88 + Global<float>(NFS_AT(earlySharedFloatTwo));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004105e0, nfs::attrib::InitParamsSpec_4105e0);
NFS_DIAGNOSTIC_CODE(0x004105e0, nfs::attrib::InitParamsSpec_4105e0);
NFS_BIND_CODE(0x0076f3d0, nfs::attrib::WRoadNav_DetermineVehicleHalfWidth);
NFS_DIAGNOSTIC_CODE(0x0076f3d0, nfs::attrib::WRoadNav_DetermineVehicleHalfWidth);
