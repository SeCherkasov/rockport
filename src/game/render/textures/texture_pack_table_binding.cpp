#include "game/render/textures/texturepack.h"

#include "game/file/archives/chunk_registration.h"
#include "core/hook.h"

namespace nfs::render {

// The original public argument cells, rather than a copied call packet.
struct __attribute__((may_alias)) TexturePackBindingArguments {
    void* records;
    void* names;
    int count;
};

static_assert(sizeof(TexturePackBindingArguments) == 12);
static_assert(offsetof(TexturePackBindingArguments, count) == 8);

namespace {

typedef void* AliasedPointer __attribute__((may_alias));

unsigned Address(const void* value) {
    return reinterpret_cast<unsigned>(value);
}

// These are borrowed cursors; TexturePack does not allocate their storage here.
struct TextureBindingCursor {
    unsigned record;
    unsigned name;
    unsigned index = 0;

    void Advance() {
        ++index;
        name += 0x20u;
        record += 0x7cu;
    }
};

// The header and its slot table can both change during a binding callback.
unsigned CurrentBindingSlot(TexturePack& pack, unsigned index) {
    const auto& current = static_cast<volatile TexturePack&>(pack);
    const unsigned header = Address(current.field_14);
    const unsigned table = Address(
        *reinterpret_cast<const volatile AliasedPointer*>(header + 0x74u));
    return table + index * 8u;
}

}  // namespace

int TexturePack::BindBorrowed(
    TexturePack* self, const volatile TexturePackBindingArguments* arguments) {
    int count = arguments->count;
    if (count <= 0) {
        return count;
    }

    // Native holds the name cursor before reading the record cursor.
    const unsigned name = Address(arguments->names);
    const unsigned record = Address(arguments->records);
    TextureBindingCursor cursor{record, name};
    for (;;) {
        const unsigned slot = CurrentBindingSlot(*self, cursor.index);
        file::TextureRecordRegistry::Bind(
            self, reinterpret_cast<void*>(cursor.record), cursor.name,
            reinterpret_cast<void*>(slot));
        count = arguments->count;
        cursor.Advance();
        if (__builtin_bit_cast(int, cursor.index) >= count) {
            return count;
        }
    }
}

int NFS_THISCALL TexturePack::BindTable(TexturePack*, void*, void*, int) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $12\n\t"
        :
        : "i"(&TexturePack::BindBorrowed));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00506090, nfs::render::TexturePack::BindTable);
NFS_DIAGNOSTIC_CODE(0x00506090, nfs::render::TexturePack::BindTable);
