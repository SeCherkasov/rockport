#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

// 0x005BAA70. Thiscall, one stack word, `ret 0x4`; the exception frame is
// not reproduced. Resizes the array of 0x1C-byte records at +0x24, with
// the count at +0x18 and the room at +0x1C. A size of zero destroys the
// old array (0x007C8F50 with the destructor 0x005BA980) and frees its
// block, and all three words are zeroed. Otherwise a new block of size *
// 0x1C + 4 takes the size first and its records are built (0x007C90A0
// with the constructor 0x005AFA60). The lesser of the size and the count
// is copied across bytewise and then cleared in the OLD array before it
// is destroyed, so its destructor runs over zeroed records; the new array
// takes its place with that lesser count and the size as its room.
using RecordsDtorFn = void NFS_STDCALL(void* first, unsigned width,
                                       int count, void* destructor);
namespace {

void DropRecords(unsigned char* array) {
    unsigned char* const block = array - 4;
    ::nfs::array::DestroyElements(
        array, 0x1cu, At<int>(block,
            0), reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005ba980u)));
    ::nfs::memory::runtime::Release(block);
}

}  // namespace

void NFS_THISCALL Reserve_5baa70(void* self, unsigned size) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (size == 0) {
        unsigned char* const array = At<unsigned char*>(at, 0x24);
        if (array != nullptr)
            DropRecords(::nfs::Opaque(array));
        At<unsigned>(at, 0x24) = 0;
        At<unsigned>(at, 0x18) = 0;
        At<unsigned>(at, 0x1c) = 0;
        return;
    }
    unsigned char* const block = static_cast<unsigned char*>(
        ::nfs::memory::runtime::Allocate(size * 0x1cu + 4u));
    unsigned char* fresh = nullptr;
    if (block != nullptr) {
        At<unsigned>(block, 0) = size;
        fresh = block + 4;
        ::nfs::array::ConstructElements(
            fresh, 0x1cu, static_cast<int>(size),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005afa60u),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005ba980u));
    }
    unsigned kept = size;
    if (size > At<unsigned>(at, 0x18))
        kept = At<unsigned>(at, 0x18);
    const unsigned bytes = kept * 0x1cu;
    ::nfs::CopyBlock(fresh, At<unsigned char*>(at, 0x24), bytes);
    ::nfs::FillBlock(At<unsigned char*>(at, 0x24), 0, bytes);
    unsigned char* const array = At<unsigned char*>(at, 0x24);
    if (array != nullptr)
        DropRecords(::nfs::Opaque(array));
    At<unsigned char*>(at, 0x24) = fresh;
    At<unsigned>(at, 0x1c) = size;
    At<unsigned>(at, 0x18) = kept;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005baa70, nfs::frontend::Reserve_5baa70);
NFS_DIAGNOSTIC_CODE(0x005baa70, nfs::frontend::Reserve_5baa70);
