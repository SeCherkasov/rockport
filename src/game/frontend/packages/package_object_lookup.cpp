#include "game/frontend/packages/package_object_lookup.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
typedef unsigned AliasWord __attribute__((may_alias));

class ObjectGuidQuery {
public:
    ObjectGuidQuery(FEPackage* package, PackageGuidQueryFrame& frame)
        : package_(package), frame_(frame), completed_(false) {}

    FEObject* Run() {
        // Own FuncInfo8D60FC has one credit: state0 -> -1, action873F60.
        // Install the accepted cleanup before any potentially aliased store.
        platform::RunWithRuntimeCleanup(WalkPackage, ResetUnwoundFinder, this);
        return frame_.finder.found;
    }

private:
    FEPackage* const package_;
    volatile PackageGuidQueryFrame& frame_;
    volatile bool completed_;

    static void WalkPackage(void* payload) {
        static_cast<ObjectGuidQuery*>(payload)->InitializeAndWalk();
    }

    void InitializeAndWalk() {
        frame_.finder.table = NFS_AT(rdata_008A2CA4, 12);
        // Original S+4 is 32 bytes above the borrowed S-1c frame. Native
        // reads that actual home only after publishing the visitor table.
        const unsigned guid = *reinterpret_cast<const volatile AliasWord*>(
            reinterpret_cast<unsigned>(&frame_) + 32u);
        frame_.cleanupState = 0;
        frame_.finder.found = nullptr;
        // Native pushes the actual finder before writing its GUID word.
        frame_.outgoingVisitor = reinterpret_cast<unsigned>(&frame_.finder);
        frame_.finder.guid = guid;
        package_->VisitObjects(const_cast<PackageGuidLookup*>(&frame_.finder));
        // The accepted cleanup boundary also calls cleanup on normal return.
        // Mark completion only after the walk succeeds, preserving native
        // state0/table on that path and keeping the unwind credit until then.
        completed_ = true;
    }

    static void ResetUnwoundFinder(void* payload) {
        auto& query = *static_cast<ObjectGuidQuery*>(payload);
        if (!query.completed_ && query.frame_.cleanupState >= 0) {
            query.frame_.cleanupState = -1;
            // Action873F60 passes the actual finder to the accepted base
            // reset5B1640. Its sole effect is this table publication.
            query.frame_.finder.table = NFS_AT(rdata_0089B05C, 8);
        }
    }
};
}  // namespace

FEObject* FEPackage::FindObjectByGuidBorrowed(PackageGuidQueryFrame& frame) {
    return ObjectGuidQuery(this, frame).Run();
}
}  // namespace nfs::frontend
