#include "game/containers/key_heap_ordering.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/containers/word_range.h"
#include "game/memory/byte_memory.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

namespace nfs::race {
}  // namespace nfs::race

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void NFS_THISCALL UnloadVault_5ee0f0(void* self);
}  // namespace nfs::attrib
namespace nfs::sweep27 {
}  // namespace nfs::sweep27



// Attach, Collect, CopyAll, Delete and others, zGameplay.obj.

namespace nfs::race {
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

}  // namespace nfs::race

namespace nfs::race {
// 0x005E7A30: uninitialized_fill_n over words, cdecl; the body reads
// three words (dest, count, value*); allocator/tag words are unread.
// 0x005EC8C0, 39 bytes. Fills `count` words from `dest` with `*value`
// through 0x005E7A30 and answers dest + count. Thiscall, `ret 0xc`.
unsigned* NFS_THISCALL FillN_5ec8c0(void*, unsigned* dest,
                                    unsigned count, const unsigned* value) {
    ::nfs::containers::FillWords(dest, count, value);
    return dest + count;
}

}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
// 0x005ED860, 18 bytes. Word `index` of the table at +0x19AC. Thiscall,
// one stack word, `ret 0x4`.
unsigned NFS_THISCALL Entry_5ed860(void* self, int index) {
    return At<unsigned*>(self, 0x19ac)[index];
}

}  // namespace nfs::race

namespace nfs::race {
// 0x00652AD0: operator new (a jump to 0x007C66D0), cdecl (size).
using New5dd7b0Fn = void*(unsigned size);

// 0x005EB640: thiscall, `ret 0x4` (into); counts (null) or writes the
// matched collections and answers the count.

// 0x005ED8F0, 38 bytes. Counts the matched collections into +0x20,
// allocates 0x1C bytes for each into +0x24 and fills them with a second
// pass of 0x005EB640. Thiscall, bare `ret`.


}  // namespace nfs::race





namespace nfs::race {
namespace {// 0x00454640, Attrib::StringToKey: cdecl.
using KeyFn5dbf60 = unsigned(const char* text);

}  // namespace

// 0x005EC420: map find, thiscall, `ret 0x8` (result, key); answers result.
using Find5edbc0Fn = void** NFS_THISCALL(void* map, void** result,
                                         unsigned* key);

// 0x005EDBC0 (field +0x14) and 0x005EDC20 (field +0x18), 54 bytes each.
// GManager value lookup: keys `name` through Attrib::StringToKey, finds it
// in the map at +0x98 (0x005EC420, no miss check -- the end node is read
// as well) and loads the float field of the node. Thiscall, `ret 0x4`.
template <unsigned Field>
float NFS_THISCALL GetValue_5edbc0(void* self, const char* name) {
    unsigned key = ::nfs::Named<KeyFn5dbf60>(&::nfs::HashString)(name);
    void* node;
    ::nfs::CodeAt<Find5edbc0Fn>(0x005ec420u)(
        static_cast<unsigned char*>(self) + 0x98, &node, &key);
    return At<float>(node, Field);
}

}  // namespace nfs::race



namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
namespace {// 0x005EC420: map find, thiscall, `ret 0x8` (result, key); answers result.
using Find5f7d00Fn = void** NFS_THISCALL(void* map, void** result,
                                         unsigned* key);

}  // namespace

// 0x005EE220, 46 bytes. Looks the key held in the first word of `self` up
// in the map at +0x98 of the manager stored at 0x0091E00C (0x005EC420, no
// miss check) and loads the float at +0x14 of the node. Thiscall, bare
// `ret`.
float NFS_THISCALL GetValue_5ee220(void* self) {
    unsigned key = At<unsigned>(self, 0x0u);
    void* node;
    ::nfs::CodeAt<Find5f7d00Fn>(0x005ec420u)(
        reinterpret_cast<unsigned char*>(::nfs::attrib::GameplayManager::Current()) + 0x98,
        &node, &key);
    return At<float>(node, 0x14u);
}

}  // namespace nfs::race

namespace nfs::race {
namespace {using ThisFn_5de740 = void NFS_THISCALL(void* self);

}  // namespace

// 0x005EECA0, 26 bytes. Unloads the vault at +0x38 (0x005EE0F0, when
// present) and clears the field; answers zero. Thiscall, no stack words,
// `ret`.
unsigned NFS_THISCALL Unload_5eeca0(void* self) {
    void* const vault = At<void*>(self, 0x38u);
    if (vault != nullptr) {
        ::nfs::Named<ThisFn_5de740>(&::nfs::attrib::UnloadVault_5ee0f0)(vault);
        At<void*>(self, 0x38u) = nullptr;
    }
    return 0u;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005EECC0, 26 bytes. Same as 0x005EECA0 for the vault at +0x44.
// Thiscall, no stack words, `ret`.
unsigned NFS_THISCALL Unload_5eecc0(void* self) {
    void* const vault = At<void*>(self, 0x44u);
    if (vault != nullptr) {
        ::nfs::Named<ThisFn_5de740>(&::nfs::attrib::UnloadVault_5ee0f0)(vault);
        At<void*>(self, 0x44u) = nullptr;
    }
    return 0u;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005ec8c0, nfs::race::FillN_5ec8c0);
NFS_DIAGNOSTIC_CODE(0x005ec8c0, nfs::race::FillN_5ec8c0);
NFS_BIND_CODE(0x005ed860, nfs::race::Entry_5ed860);
NFS_DIAGNOSTIC_CODE(0x005ed860, nfs::race::Entry_5ed860);
NFS_BIND_CODE(0x005edbc0, nfs::race::GetValue_5edbc0<0x14u>);
NFS_DIAGNOSTIC_CODE(0x005edbc0, nfs::race::GetValue_5edbc0<0x14u>);
NFS_BIND_CODE(0x005edc20, nfs::race::GetValue_5edbc0<0x18u>);
NFS_DIAGNOSTIC_CODE(0x005edc20, nfs::race::GetValue_5edbc0<0x18u>);
NFS_BIND_CODE(0x005ee220, nfs::race::GetValue_5ee220);
NFS_DIAGNOSTIC_CODE(0x005ee220, nfs::race::GetValue_5ee220);
NFS_BIND_CODE(0x005eeca0, nfs::race::Unload_5eeca0);
NFS_DIAGNOSTIC_CODE(0x005eeca0, nfs::race::Unload_5eeca0);
NFS_BIND_CODE(0x005eecc0, nfs::race::Unload_5eecc0);
NFS_DIAGNOSTIC_CODE(0x005eecc0, nfs::race::Unload_5eecc0);
