#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::render {

// TexturePack, as its methods read it. Offsets are from the bodies at
// 0x004FCDB0, 0x004FCEA0, 0x00506090, 0x005060E0; size is not known (no allocation
// site read).
struct TexturePackRelocationArguments;
struct TexturePackTableArguments;
struct TexturePackBindingArguments;

struct TexturePack {
    unsigned char pad_0[0x14];
    void* field_14;
    int field_18;

    // Results transport the native full EAX, including notification residue.
    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL RelocateBindings(
        TexturePack* self, unsigned moved, unsigned origin, unsigned bytes);
    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL UnbindTable(
        TexturePack* self, void* records, void* names, int count);

    // Binds held record/name cursors; callbacks can update the public count cell.
    __attribute__((naked, noipa))
    static int NFS_THISCALL BindTable(
        TexturePack* self, void* records, void* names, int count);

private:
    __attribute__((noipa, force_align_arg_pointer))
    static int BindBorrowed(
        TexturePack* self, const volatile TexturePackBindingArguments* arguments);
    __attribute__((noipa))
    static unsigned RelocateBorrowed(
        TexturePack* self, const volatile TexturePackRelocationArguments* arguments);
    __attribute__((noipa))
    static unsigned UnbindBorrowed(
        TexturePack* self, const volatile TexturePackTableArguments* arguments);
};

static_assert(offsetof(TexturePack, field_14) == 0x14);
static_assert(offsetof(TexturePack, field_18) == 0x18);

}  // namespace nfs::render
