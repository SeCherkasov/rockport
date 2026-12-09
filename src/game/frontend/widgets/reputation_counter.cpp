#include "game/frontend/widgets/reputation_counter.h"
#include "game/frontend/widgets/feobject.h"

#include "core/hook.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned value);

// The selection predicate promises AL only, not the upper three bytes.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL ReputationCounter::Update(ReputationCounter* counter,
                                          void* unread) {
    (void)unread;
    if (counter->text == nullptr) {
        return;
    }

    using IsSelected = unsigned char(void*, unsigned);
    const int count = counter->remainingUpdates;
    if (count > 0) {
        counter->remainingUpdates = count - 1;
        PublishField_515c00(counter->marker, 0x7d0171e4u);
        FEString::Format(counter->text,
                         reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)),
                         counter->value);
        if (CodeAt<IsSelected>(0x00514da0u)(counter->selection, 0x5079c8f8u) != 0) {
            return;
        }
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(counter->selection), 0x5079c8f8u, 1);
        return;
    }

    if (CodeAt<IsSelected>(0x00514da0u)(counter->selection, 0x5079c8f8u) == 0) {
        return;
    }
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(counter->selection), 0x033113acu, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005669b0, nfs::frontend::ReputationCounter::Update);
NFS_DIAGNOSTIC_CODE(0x005669b0, nfs::frontend::ReputationCounter::Update);
