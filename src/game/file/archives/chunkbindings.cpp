#include "game/memory/pools/pooled_list_nodes.h"
#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/solid_section_registry.h"
#include "game/file/archives/section_texture_bindings.h"
#include "game/file/archives/solid_resource_bindings.h"
#include "game/render/particles/emittersystem.h"
#include <bit>
#include "game/render/textures/texture_animations.h"
#include "game/render/resources/keyed_render_records.h"
#include "game/render/textures/replacement_texture_tables.h"
#include "game/file/archives/resource_file.h"
#include "core/field.h"
#include "game/file/legacy/streampack.h"
#include "game/file/archives/stream_pack_registry.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The 0x00502FF0..0x00505350 block: the registry that keeps the game's
// streamed records and the objects bound to them in step with one another.
//
// The whole file turns on three shapes, and each one is what decides how the
// C++ below reads.
//
// The first is the doubly linked ring whose head is not a node but a fixed
// address -- 0x00916A40, 0x009173F8, 0x0091C160, 0x009175D0, 0x00917400.  The
// walk ends when the forward word comes back to the head, so the head is both
// the sentinel and the anchor; every one of them is taken through
// ::nfs::Opaque so that the unrolled compare against the end does not put an
// address in our code that the original never names.
//
// The second is the eight-byte binding table at +0x2C whose length is the
// SIGNED byte at +0x19 (or +0x1A for the +0x3C table).  Every loop over it
// reloads that byte on each turn, because the original does: the callee it
// runs may shorten the table under it.
//
// The third is the pair of pass-throughs at 0x00504120 and 0x00504160.
// Neither writes ecx, and 0x00504000 behind them reads it as `this`; they are
// thiscall with a `self` they only forward, not cdecl helpers.


namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math

namespace nfs::file {
struct TextureRecordRegistryEntries {
    static int __attribute__((used, noinline)) SetName(TextureRecordSetNameArguments* arguments) {
        return TextureRecordRegistry::SetNameBorrowed(*arguments);
    }
    static int __attribute__((used, noinline)) SwapNames(TextureRecordSwapNameArguments* arguments) {
        return TextureRecordRegistry::SwapNamesBorrowed(*arguments);
    }
};

namespace {

template <class T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

void NFS_THISCALL TextureAnimPack_InitAnims(void* self) {
    render::TextureAnimations::InitializePack(
        static_cast<render::TextureAnimationPackState*>(self));
}

void* FindRecord_503200(unsigned key) {
    return render::TextureAnimations::FindRecordByKey(key);
}

// Preserve post-acquisition reads from the physical native argument cells.
int __attribute__((naked, noinline)) Store_503640(unsigned, const unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&TextureRecordRegistryEntries::SetName));
}

int __attribute__((naked, noinline)) Swap_5036a0(unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&TextureRecordRegistryEntries::SwapNames));
}

// 0x005039F0.  Clear the object.  The words the original leaves alone -- 0x1C,
// 0x24, 0x28, 0x2C, 0x3C, 0x44..0x4C -- are left alone here too; the fill is
// written out by hand because at -O3 a loop over it becomes a memset the
// original does not call.  The original leaves `this` in eax.
void* NFS_THISCALL Clear_5039f0(void* self) {
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x58) = 0;
    At<unsigned>(self, 0x54) = 0;
    At<unsigned>(self, 0x50) = 0;
    At<unsigned>(self, 0x5c) = 0;
    At<unsigned>(self, 0x60) = 0;
    At<unsigned>(self, 0x64) = 0;
    At<unsigned short>(self, 0x68) = 0;
    At<unsigned short>(self, 0x6a) = 0;
    At<unsigned short>(self, 0x6c) = 0;
    At<unsigned char>(self, 0x6e) = 0;
    At<unsigned char>(self, 0x6f) = 0;
    return self;
}

// 0x005042F0: cdecl chunk loader, full EAX tag acceptance and bare ret.
int Accept_5042f0(void* block) {
    return render::KeyedRenderRecords::LoadChunk(
        static_cast<const render::KeyedRenderRecordChunk*>(block));
}

void* NFS_THISCALL PushFront_504380(void* self, void* value) {
    return SectionTextureBindings::PushDependency(self, value);
}

// 0x00504120 and 0x00504160.  Neither of these writes ecx and 0x00504000
// reads it as `this`, so both are thiscall and both only forward it.
//
// 0x00504120 hands the callee a copy of the caller's three words rather than
// the caller's own storage; 0x00504160 answers one outright when bit 17 of the
// subject's word at +0x18 is set, and otherwise splits the subject into the
// span at +0x50 and the value at +0x64.
unsigned char NFS_THISCALL ForwardCopy_504120(void* self, const unsigned* triple,
                                              unsigned second, unsigned third,
                                              unsigned fourth) {
    unsigned copy[3];
    copy[0] = triple[0];
    copy[1] = triple[1];
    copy[2] = triple[2];
    return static_cast<::nfs::render::EmitterSystem*>(self)->IsWithinRange(
        reinterpret_cast<const float*>(copy), std::bit_cast<float>(second),
        third, std::bit_cast<float>(fourth));
}

unsigned char NFS_THISCALL ForwardField_504160(void* self, void* subject,
                                               unsigned second, unsigned third) {
    if ((At<unsigned>(subject, 0x18) & 0x20000u) != 0) {
        return 1;
    }
    return static_cast<::nfs::render::EmitterSystem*>(self)->IsWithinRange(
        reinterpret_cast<const float*>(static_cast<unsigned char*>(subject) + 0x50),
        std::bit_cast<float>(At<unsigned>(subject, 0x64)), second,
        std::bit_cast<float>(third));
}

// 0x00504F10.  Find the binding whose key is the old one and re-point it at
// the new one, re-making the record behind it.  The table is at +0x2C of the
// object at +0x0C and its length is the signed byte at +0x19.  The original
// writes the new key into the slot before it calls, so that order is kept.
int NFS_THISCALL Rebind_504f10(void* self, unsigned oldKey, unsigned newKey) {
    return SolidResourceBindings::ReplaceTextureKey(self, oldKey, newKey);
}

// 0x00505050.  Two entirely separate halves picked by the flag at 0x00925860.
//
// Non-zero: drain the ring at 0x009175D0, moving every member to the tail of
// the ring that lives at +0x88 of the object named by its own word at +0x0C.
//
// Zero: walk the ring at 0x00917400 and re-file each member under whatever
// 0x005018F0 now answers for its key at +0x08 -- to that object's ring at
// +0x88, or back to the ring's own tail through 0x00917404 when the answer is
// null -- and record the answer at +0x0C.  A member whose remembered answer
// has not changed is left where it is.  The elapsed time of the walk feeds the
// four counters at 0x00915FBC..0x00915FD0.
void NotifySolidLoader(unsigned sectionBits) {
    SolidSectionRegistry::RebindPendingReferences(reinterpret_cast<void*>(sectionBits));
}

// 0x00505190.  Resolve the second key through 0x00502820 and point every entry
// of the table at self+0x3C whose key is the first one at the answer.  The
// original does not stop at the first match, and it hands the answer back.
void* NFS_THISCALL Repoint_505190(void* self, unsigned oldKey, unsigned newKey) {
    return SolidResourceBindings::RepointSecondaryKey(self, oldKey, newKey);
}

// 0x005051D0.  Re-make the record behind every binding of the table at +0x2C.
// The flag at 0x00925860 turns the whole thing off.
void NFS_THISCALL Remake_5051d0(void* self) {
    SolidResourceBindings::ResolveTextures(self);
}

// 0x00505210.  The same for the other table, the one at +0x3C counted by the
// signed byte at +0x1A, resolved through 0x00502820 instead.
void NFS_THISCALL Resolve_505210(void* self) {
    SolidResourceBindings::ResolveSecondary(self);
}

// 0x00505240.  Re-acquire every binding that still holds the global at
// 0x00916040 and answer whether any of them moved.  The answer is a byte: the
// original leaves the rest of eax as it found it.
unsigned char NFS_THISCALL eSolid_NotifyTextureLoading(void* self, void* owner) {
    return SolidResourceBindings::TexturesLoaded(self, owner);
}

// 0x005052B0.  The same walk, but the binding is re-acquired when the record
// it holds names this owner at +0x68, and the full three-step fallback runs:
// look the key up, then make it, then the global at 0x00916040 with the trap
// behind it.
unsigned char NFS_THISCALL eSolid_NotifyTextureUnloading(void* self, void* owner) {
    return SolidResourceBindings::TexturesUnloaded(self, owner);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00502ff0, nfs::file::TextureAnimPack_InitAnims);
NFS_DIAGNOSTIC_CODE(0x00502ff0, nfs::file::TextureAnimPack_InitAnims);
NFS_BIND_CODE(0x00503200, nfs::file::FindRecord_503200);
NFS_DIAGNOSTIC_CODE(0x00503200, nfs::file::FindRecord_503200);
NFS_BIND_CODE(0x00503640, nfs::file::Store_503640);
NFS_DIAGNOSTIC_CODE(0x00503640, nfs::file::Store_503640);
NFS_BIND_CODE(0x005036a0, nfs::file::Swap_5036a0);
NFS_DIAGNOSTIC_CODE(0x005036a0, nfs::file::Swap_5036a0);
NFS_BIND_CODE(0x005039f0, nfs::file::Clear_5039f0);
NFS_DIAGNOSTIC_CODE(0x005039f0, nfs::file::Clear_5039f0);
NFS_BIND_CODE(0x005042f0, nfs::file::Accept_5042f0);
NFS_DIAGNOSTIC_CODE(0x005042f0, nfs::file::Accept_5042f0);
NFS_BIND_CODE(0x00504120, nfs::file::ForwardCopy_504120);
NFS_DIAGNOSTIC_CODE(0x00504120, nfs::file::ForwardCopy_504120);
NFS_BIND_CODE(0x00504160, nfs::file::ForwardField_504160);
NFS_DIAGNOSTIC_CODE(0x00504160, nfs::file::ForwardField_504160);
NFS_BIND_CODE(0x00504380, nfs::file::PushFront_504380);
NFS_DIAGNOSTIC_CODE(0x00504380, nfs::file::PushFront_504380);
NFS_BIND_CODE(0x005043c0, nfs::file::PushFront_504380);
NFS_DIAGNOSTIC_CODE(0x005043c0, nfs::file::PushFront_504380);
NFS_BIND_CODE(0x00504f10, nfs::file::Rebind_504f10);
NFS_DIAGNOSTIC_CODE(0x00504f10, nfs::file::Rebind_504f10);
NFS_BIND_CODE(0x00505050, nfs::file::NotifySolidLoader);
NFS_DIAGNOSTIC_CODE(0x00505050, nfs::file::NotifySolidLoader);
NFS_BIND_CODE(0x00505190, nfs::file::Repoint_505190);
NFS_DIAGNOSTIC_CODE(0x00505190, nfs::file::Repoint_505190);
NFS_BIND_CODE(0x005051d0, nfs::file::Remake_5051d0);
NFS_DIAGNOSTIC_CODE(0x005051d0, nfs::file::Remake_5051d0);
NFS_BIND_CODE(0x00505210, nfs::file::Resolve_505210);
NFS_DIAGNOSTIC_CODE(0x00505210, nfs::file::Resolve_505210);
NFS_BIND_CODE(0x00505240, nfs::file::eSolid_NotifyTextureLoading);
NFS_DIAGNOSTIC_CODE(0x00505240, nfs::file::eSolid_NotifyTextureLoading);
NFS_BIND_CODE(0x005052b0, nfs::file::eSolid_NotifyTextureUnloading);
NFS_DIAGNOSTIC_CODE(0x005052b0, nfs::file::eSolid_NotifyTextureUnloading);
