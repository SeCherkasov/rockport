#include "game/frontend/engine/frontend_controller_slot.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// SelectAndMark, zFe.obj.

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
void MarkSubtree(void* node);
}  // namespace nfs::frontend

namespace nfs::sweep07 {using ::nfs::frontend::FindByMatcher;
using ::nfs::frontend::LookupName;
using ::nfs::frontend::MarkSubtree;
}  // namespace nfs::sweep07

namespace nfs::sweep07 {
// 0x00527DB0 / 0x00527DF0. Look a name up in the global registry at
// 0x91CADC, match it against `key`, and mark or clear the resulting subtree.
// A failed lookup at any stage still reaches MarkSubtree/ClearSubtree with a
// null node -- the original does not guard the call, so neither does this.
void SelectAndMark(const char* name, const void* key) {
    void* node = nullptr;
    if (name != nullptr) {
        void* const found = LookupName(NFS_OBJ(publishedFrontendController), name);
        if (found != nullptr) {
            node = FindByMatcher(found, key);
        }
    }
    MarkSubtree(node);
}

}  // namespace nfs::sweep07

NFS_BIND_CODE(0x00527db0, nfs::sweep07::SelectAndMark);
NFS_DIAGNOSTIC_CODE(0x00527db0, nfs::sweep07::SelectAndMark);
