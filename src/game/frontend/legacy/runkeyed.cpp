#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// RunKeyed, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005BEB10, 54 bytes. Finds the entry keyed by the second word (+0xC)
// in the chain of the first word's +0x5C (link +0x4) and, when found,
// hands it 0, the first word and the third to 0x005BBC00 (thiscall,
// `ret 0x10`). ecx is never written and reaches 0x005BBC00 as its object:
// thiscall, `ret 0xc`.
using Run5beb10Fn = void NFS_THISCALL(void* self, void* entry, unsigned zero,
                                      void* owner, unsigned word);

void NFS_THISCALL RunKeyed_5beb10(void* self, void* owner, unsigned key,
                                  unsigned word) {
    for (void* entry = At<void*>(owner, 0x5c); entry != nullptr;
         entry = At<void*>(entry, 0x4)) {
        if (At<unsigned>(entry, 0xc) == key) {
            ::nfs::CodeAt<Run5beb10Fn>(0x005bbc00u)(self, entry, 0, owner,
                                                    word);
            return;
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005beb10, nfs::frontend::RunKeyed_5beb10);
NFS_DIAGNOSTIC_CODE(0x005beb10, nfs::frontend::RunKeyed_5beb10);
