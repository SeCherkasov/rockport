#include "game/file/archives/archive_resource_storage.h"
#include "game/render/resources/render_resource_fixups.h"
#include "game/render/textures/texturepack.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/file/archives/key_presence_table.h"
#include "game/file/archives/section_texture_bindings.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::render {
void NFS_THISCALL Init_6ddd90(void* self);
}
namespace nfs::sweep22 {
void FEngFontNotifyTextureLoading(void* owner, unsigned char latch);
}

namespace nfs::render {
struct __attribute__((may_alias)) TexturePackRelocationArguments {
    unsigned moved;
    unsigned origin;
    unsigned bytes;
};
struct __attribute__((may_alias)) TexturePackTableArguments {
    void* records;
    void* names;
    unsigned count;
};
static_assert(sizeof(TexturePackRelocationArguments) == 12);
static_assert(offsetof(TexturePackRelocationArguments, bytes) == 8);
static_assert(sizeof(TexturePackTableArguments) == 12);
static_assert(offsetof(TexturePackTableArguments, count) == 8);

namespace {
template<class T> volatile T& Word(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *OpaqueAt<volatile Aliased>(address);
}
template<class T> volatile T& Field(const void* object, unsigned offset) {
    return Word<T>(reinterpret_cast<unsigned>(object) + offset);
}
int Signed(unsigned bits) { return std::bit_cast<int>(bits); }

bool Contains(unsigned value, unsigned origin,
              const volatile TexturePackRelocationArguments* arguments) {
    if (Signed(value) < Signed(origin)) return false;
    const unsigned bytes = arguments->bytes;
    return Signed(value) < Signed(origin + bytes);
}

// The accepted frontend operation is void. This bridge transports its physical
// EAX without assigning it a new source-level status or calling convention.
unsigned __attribute__((naked, noipa)) RefreshFontReply(void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "pushl $1\n\tpushl 8(%%ebp)\n\tcall %P[refresh]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret"
        : : [refresh] "i"(&::nfs::sweep22::FEngFontNotifyTextureLoading) : "memory");
}
}  // namespace

unsigned TexturePack::RelocateBorrowed(
    TexturePack* self, const volatile TexturePackRelocationArguments* arguments) {
    void* last = nullptr;
    unsigned matched = 0;
    unsigned index = 0;
    if (Field<int>(self, 0x18) > 0) {
        const unsigned moved = arguments->moved;
        const unsigned origin = arguments->origin;
        do {
            void* const owner = Field<void*>(self, 0x14);
            const unsigned table = Field<unsigned>(owner, 0x74);
            void* const record = Word<void*>(table + index * 8u + 4u);
            if (record != nullptr) {
                bool first = false;
                if (Field<unsigned>(record, 0x38) != 0) {
                    const unsigned value = Field<unsigned>(record, 0x30);
                    if (Contains(value, origin, arguments)) {
                        Field<unsigned>(record, 0x70) = value - origin + moved;
                        first = true;
                    }
                }
                bool second = false;
                if (Field<unsigned>(record, 0x3c) != 0) {
                    const unsigned value = Field<unsigned>(record, 0x34);
                    if (Contains(value, origin, arguments)) {
                        Field<unsigned>(record, 0x74) = value - origin + moved;
                        second = true;
                    }
                }
                if ((second || first) && Field<unsigned>(record, 0x70) != 0) {
                    Init_6ddd90(record);
                    ++matched;
                    last = record;
                }
            }
            const int count = Field<int>(self, 0x18);
            ++index;
            if (Signed(index) >= count) break;
        } while (true);
    }
    void* const only = matched == 1 ? last : nullptr;
    file::SectionTextureBindings::NotifyOwner(self, only, 1);
    const unsigned reply = RefreshFontReply(self);
    Word<unsigned>(NFS_ADDR(::nfs::render::RenderResourceFixups::TextureBindingsDirty())) = 1;
    return reply;
}

unsigned TexturePack::UnbindBorrowed(
    TexturePack* self, const volatile TexturePackTableArguments* arguments) {
    unsigned count = arguments->count;
    if (Signed(count) <= 0) return count;
    unsigned cursor = reinterpret_cast<unsigned>(arguments->records) + 0x24u;
    unsigned index = 0;
    do {
        void* const holder = Field<void*>(self, 0x14);
        const unsigned table = Field<unsigned>(holder, 0x74);
        unsigned record = table + index * 8u;
        if (record == 0 && holder != nullptr && table != 0) {
            const int tableCount = Field<int>(self, 0x18);
            const unsigned key = Word<unsigned>(cursor);
            record = reinterpret_cast<unsigned>(file::SortedRecordTable::FindFirst(
                key, reinterpret_cast<void*>(table), tableCount, 0u, 8u));
        }
        if (record != 0) {
            Word<unsigned>(record + 4u) = 0;
            const unsigned key = Word<unsigned>(cursor);
            file::KeyPresenceTable::DropGlobalVolatile(key);
        }
        if (Word<unsigned>(NFS_ADDR(::nfs::file::DefaultTextureEntrySlot())) == cursor - 0x24u)
            Word<unsigned>(NFS_ADDR(::nfs::file::DefaultTextureEntrySlot())) = 0;
        count = arguments->count;
        ++index;
        cursor += 0x7cu;
    } while (Signed(index) < Signed(count));
    return count;
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL TexturePack::RelocateBindings(TexturePack*, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[run]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $12"
        : : [run] "i"(&TexturePack::RelocateBorrowed) : "memory");
}
__attribute__((naked, noipa))
unsigned NFS_THISCALL TexturePack::UnbindTable(TexturePack*, void*, void*, int) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[run]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $12"
        : : [run] "i"(&TexturePack::UnbindBorrowed) : "memory");
}
}  // namespace nfs::render

NFS_BIND_CODE(0x004fcdb0, nfs::render::TexturePack::RelocateBindings);
NFS_DIAGNOSTIC_CODE(0x004fcdb0, nfs::render::TexturePack::RelocateBindings);
NFS_BIND_CODE(0x005060e0, nfs::render::TexturePack::UnbindTable);
NFS_DIAGNOSTIC_CODE(0x005060e0, nfs::render::TexturePack::UnbindTable);
