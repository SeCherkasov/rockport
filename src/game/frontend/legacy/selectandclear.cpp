#include "game/frontend/engine/frontend_controller_slot.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// SelectAndClear, zFe.obj.

namespace nfs::sweep07 {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::sweep07

// Already ours, reached by name. The six live in nfs::unknown
// (frontend/nodewalk.cpp), so that is where they are declared: the mangled name
// carries the namespace, and a declaration in ours would name a function that
// nothing defines.
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
void ClearSubtree(void* node);
}  // namespace nfs::frontend

namespace nfs::sweep07 {
using ::nfs::frontend::ClearSubtree;
using ::nfs::frontend::FindByMatcher;
using ::nfs::frontend::LookupName;
}  // namespace nfs::sweep07

namespace nfs::sweep07 {
void SelectAndClear(const char* name, const void* key) {
    void* node = nullptr;
    if (name != nullptr) {
        void* const found = LookupName(NFS_OBJ(publishedFrontendController), name);
        if (found != nullptr) {
            node = FindByMatcher(found, key);
        }
    }
    ClearSubtree(node);
}

}  // namespace nfs::sweep07

NFS_BIND_CODE(0x00527df0, nfs::sweep07::SelectAndClear);
NFS_DIAGNOSTIC_CODE(0x00527df0, nfs::sweep07::SelectAndClear);
