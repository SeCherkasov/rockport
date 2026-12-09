#include "game/frontend/packages/package_object_initialization.h"

#include "game/frontend/scripts/fescript.h"
#include "game/frontend/widgets/feobject.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
// Capture the full physical reply of the accepted traversal entry. This does
// not establish new equivalence for its undocumented original upper EAX bits.
extern "C" unsigned PackageInitializeVisitReply(FEPackage*, PackageObjectInitializer*);

namespace {
constexpr unsigned kInitializationScriptKey = 0x001744b3u;
constexpr unsigned kInitializedObjectFlags = 0x03c00000u;

class PackageObjectInitialization {
public:
    PackageObjectInitialization(FEPackage* package, PackageObjectInitializationFrame& frame)
        : package_(package), frame_(frame), completed_(false), reply_(0) {}

    unsigned Run() {
        platform::RunWithRuntimeCleanup(InitializeAndVisit, ResetUnwoundVisitor, this);
        return reply_;
    }

private:
    FEPackage* const package_;
    volatile PackageObjectInitializationFrame& frame_;
    volatile bool completed_;
    unsigned reply_;

    static void InitializeAndVisit(void* payload) {
        auto& scope = *static_cast<PackageObjectInitialization*>(payload);
        scope.frame_.visitor.table = NFS_AT(rdata_008A2C68, 0x18);
        scope.frame_.outgoingVisitor = reinterpret_cast<unsigned>(&scope.frame_.visitor);
        scope.frame_.cleanupState = 0;
        scope.reply_ = PackageInitializeVisitReply(scope.package_,
            const_cast<PackageObjectInitializer*>(&scope.frame_.visitor));
        // The accepted framework invokes cleanup on normal return too.
        scope.completed_ = true;
    }

    static void ResetUnwoundVisitor(void* payload) {
        auto& scope = *static_cast<PackageObjectInitialization*>(payload);
        if (!scope.completed_ && scope.frame_.cleanupState >= 0) {
            scope.frame_.cleanupState = -1;
            // Own action873F20 passes actual visitorS-10 to base reset5B0820.
            scope.frame_.visitor.table = NFS_AT(rdata_0089B05C, 8);
        }
    }
};
}  // namespace

unsigned FEPackage::InitializeObjectStatesBorrowed(PackageObjectInitializationFrame& frame) {
    return PackageObjectInitialization(this, frame).Run();
}

unsigned FEObject::InitializePackageScriptState() {
    auto* const fields = static_cast<volatile FEObject*>(this);
    auto* script = static_cast<FEScript*>(fields->scripts);
    while (script != nullptr) {
        auto* const entry = static_cast<volatile FEScript*>(script);
        if (entry->nameHash == kInitializationScriptKey) break;
        // This intrusive list follows +4, distinct from FEScript::next at +18.
        script = reinterpret_cast<FEScript*>(entry->field_4);
    }
    fields->currentScript = script;
    if (script != nullptr) ApplyCurrentTrackOffsets();
    // The apply callback may replace currentScript. Native reloads it and
    // unconditionally clears position, including the native null-write path.
    auto* const current = static_cast<FEScript*>(fields->currentScript);
    static_cast<volatile FEScript*>(current)->position = 0;
    fields->flags = fields->flags | kInitializedObjectFlags;
    return (reinterpret_cast<unsigned>(current) & 0xffffff00u) | 1u;
}
}  // namespace nfs::frontend
