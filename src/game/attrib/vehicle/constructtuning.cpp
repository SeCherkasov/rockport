#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL PublishBlendedSkyState_769580(void* self, float key);
}  // namespace nfs::attrib
namespace nfs::math {
void NFS_THISCALL AdvanceSkyPhase_769360(void* self);
}  // namespace nfs::math



// ConstructTuning, zWorld2.obj.

// 0x00770D70 -- the constructor of the object at 0x009B392C: eight attribute
// handles and a table of tuning constants.
//
// thiscall, `ret` with no operand, no stack arguments, and it answers with
// `this` in eax. That answer is not decoration: its only caller, 0x006BF290,
// does `call; mov ds:0x9b392c,eax` -- the global is written from the return
// value and from nowhere else, so a `void` replacement would publish whatever
// our own code happened to leave in eax.
//
// -- the frame we do not build --------------------------------------------
//
// The original opens with the MSVC structured-exception prologue -- `push -1;
// push 0x881ae0; push fs:0; mov fs:0,esp` -- and keeps a running try level in
// the frame (`mov BYTE PTR [esp+0x20],N`) that counts how many of the eight
// handles have been built. That machinery exists for one purpose: if the Nth
// handle constructor threw, the unwind would destroy the N-1 already built.
//
// It is not reproduced, and the reason is that there is nothing to unwind
// from. 0x00770CF0 is the whole of what runs inside the guarded region, and
// its body is three calls -- Attrib_FindCollection (0x00455FD0),
// Attrib_HandleInit (0x00452380) and, when the handle came back without a
// collection, Attrib_DefaultValuePtr (0x006269B0) -- followed by a store. It
// carries a scope table of its own for the same formal reason and reaches no
// throw either. Our module is built `-fno-exceptions` and could not register
// an unwind frame in any case. What is lost is the destruction of the handles
// built so far during an exception that does not happen; what is kept is every
// store the constructor makes, in the order it makes them.
//
// -- the eight handles ----------------------------------------------------
//
// 0x00770CF0 is `ret 0xc`: thiscall, three stack arguments, called as
// (hash, 0, 0). The eight sub-objects sit at +0xC0 and every 0x14 bytes after
// it, and each is bound to one attribute key by hash. The keys are not
// resolved here on purpose -- `python3 -m nfsre names` is where a hash becomes
// a name, and inventing one would be worse than leaving the number.
//
// -- the constants --------------------------------------------------------
//
// Everything from +0x00 to +0x9C is written as an immediate word, never
// through the register stack, so it goes back as a word: `::nfs::StoreWord`
// copies the bytes rather than assigning through a type, and the bit pattern
// that lands is the one the original stored. The decoded values are in the
// comments; +0x04 is the odd one out at 0xFFFFFFFF, which is -1 as an int and
// not a float at all.
//
// Two of the slots are written twice, and the order matters: +0x2C and +0x3C
// are set inside the first run and then set again afterwards -- +0x2C to the
// same 1.0f, +0x3C from 1.0f to 4.0f. The second write is what survives, so
// the run is written out in the original's order rather than folded.
//
// The gaps are real. +0x14 through +0x1C, +0x50 through +0x5C, +0x68, +0x6C
// and +0xA0 through +0xAC are never touched here; the two calls at the end
// fill some of them. Writing past +0x9C into those gaps would be writing where
// the original does not.

namespace nfs::attrib {
namespace {

inline void Word(void* self, unsigned offset, unsigned bits) {
    ::nfs::StoreWord(self, offset, bits);
}

// 0x00770CF0 -- bind one attribute handle. thiscall, `ret 0xc`.
inline void BindHandle(void* handle, unsigned key) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned, unsigned, unsigned)>(
        0x00770cf0u)(handle, key, 0u, 0u);
}

inline void* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

void* NFS_THISCALL ConstructTuning_770d70(void* self) {
    BindHandle(Offset(self, 0x0c0), 0x3dcfa673u);
    BindHandle(Offset(self, 0x0d4), 0xb902cfadu);
    BindHandle(Offset(self, 0x0e8), 0x59c373c3u);
    BindHandle(Offset(self, 0x0fc), 0xd835d0c8u);
    BindHandle(Offset(self, 0x110), 0xa01a3942u);
    BindHandle(Offset(self, 0x124), 0x0e1c797cu);
    BindHandle(Offset(self, 0x138), 0x94abdff0u);
    BindHandle(Offset(self, 0x14c), 0x919b6689u);

    Word(self, 0x20, 0x3f1c28f6u);  // 0.61f
    Word(self, 0x24, 0x3efae148u);  // 0.49f
    Word(self, 0x28, 0x3e6b851fu);  // 0.23f
    Word(self, 0x2c, 0x3f800000u);  // 1.0f  -- written again below
    Word(self, 0x30, 0x3e0f5c29u);  // 0.14f
    Word(self, 0x34, 0x3e23d70au);  // 0.16f
    Word(self, 0x38, 0x3e6147aeu);  // 0.22f
    Word(self, 0x3c, 0x3f800000u);  // 1.0f  -- replaced by 4.0f below
    Word(self, 0x40, 0x3f147ae1u);  // 0.58f
    Word(self, 0x44, 0x3f07ae14u);  // 0.53f
    Word(self, 0x48, 0x3ed70a3du);  // 0.42f
    Word(self, 0x4c, 0x3f800000u);  // 1.0f
    Word(self, 0x60, 0x3f800000u);  // 1.0f
    Word(self, 0x64, 0x40200000u);  // 2.5f
    Word(self, 0x70, 0x3e8a3d71u);  // 0.27f
    Word(self, 0x74, 0x3eeb851fu);  // 0.46f
    Word(self, 0x78, 0x3f75c28fu);  // 0.96f
    Word(self, 0x7c, 0x3f800000u);  // 1.0f
    Word(self, 0x80, 0x3e428f5cu);  // 0.19f
    Word(self, 0x84, 0x3e800000u);  // 0.25f
    Word(self, 0x88, 0x3ec28f5cu);  // 0.38f
    Word(self, 0x8c, 0x3f800000u);  // 1.0f
    Word(self, 0x90, 0x40000000u);  // 2.0f
    Word(self, 0x94, 0x00000000u);  // 0.0f
    Word(self, 0x98, 0x41000000u);  // 8.0f
    Word(self, 0x9c, 0xbe23d70au);  // -0.16f

    Word(self, 0x2c, 0x3f800000u);  // 1.0f again, same value
    Word(self, 0x3c, 0x40800000u);  // 4.0f, over the 1.0f above

    Word(self, 0x00, 0x3f800000u);  // 1.0f
    Word(self, 0x08, 0x3ee66666u);  // 0.45f
    Word(self, 0x0c, 0x4051eb85u);  // 3.28f
    Word(self, 0x10, 0x3f000000u);  // 0.5f
    Word(self, 0x04, 0xffffffffu);  // -1 as an int, not a float

    // 0x00769360 -- `ret`, thiscall, no stack arguments.
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::math::AdvanceSkyPhase_769360)(self);
    // 0x00769580 -- `ret 0x4`, thiscall, one float on the stack.
    ::nfs::Named<void NFS_THISCALL(void*, float)>(&::nfs::attrib::PublishBlendedSkyState_769580)(self, 0.1f);

    Word(self, 0xbc, 0x3f800000u);  // 1.0f
    Word(self, 0xb0, 0x3f1c28f6u);  // 0.61f
    Word(self, 0xb4, 0x3efae148u);  // 0.49f
    Word(self, 0xb8, 0x3e6b851fu);  // 0.23f

    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00770d70, nfs::attrib::ConstructTuning_770d70);
NFS_DIAGNOSTIC_CODE(0x00770d70, nfs::attrib::ConstructTuning_770d70);
