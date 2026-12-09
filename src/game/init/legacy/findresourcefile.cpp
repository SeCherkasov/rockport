#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// FindResourceFile, zMisc.obj.

namespace nfs::init {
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

// 0x00659020, 58 bytes. FindResourceFile: walks the circular list whose
// sentinel is 0x009259A4 (first node at 0x009259A8, next at +0x4) and
// answers the node whose name (+0x1C) equals the argument by bStrCmp
// (0x00460D20, cdecl, two words), or 0. cdecl, ret.
using Compare659020Fn = int(const char* left, const char* right);

void* FindResourceFile_659020(const char* name) {
    void* const sentinel = reinterpret_cast<void*>(NFS_AT(bss_009259A4));
    for (void* node = NFS_OBJ(bss_009259A4, .field_04); node != sentinel;
         node = At<void*>(node, 0x4)) {
        if (::nfs::Named<Compare659020Fn>(&::nfs::str::Compare)(
                At<const char*>(node, 0x1c), name) == 0) {
            return node;
        }
    }
    return nullptr;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00659020, nfs::init::FindResourceFile_659020);
NFS_DIAGNOSTIC_CODE(0x00659020, nfs::init::FindResourceFile_659020);
