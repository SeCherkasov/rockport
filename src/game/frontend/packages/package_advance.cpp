#include "game/frontend/packages/fepackage.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

namespace {
struct __attribute__((may_alias)) ObjectLinks {
    unsigned unk_00;
    ObjectLinks* next;
};
static_assert(offsetof(ObjectLinks, next) == 4);

struct PendingVisit {
    FEPackage* package;
    struct Visitor {
        unsigned table;
        FEPackage* package;
    } visitor;
    volatile bool armed = false;
};
static_assert(sizeof(PendingVisit::Visitor) == 8);

void VisitPending(void* payload) {
    auto& scope = *static_cast<PendingVisit*>(payload);
    auto* const visitor = static_cast<volatile PendingVisit::Visitor*>(&scope.visitor);
    visitor->table = NFS_AT(rdata_008A2CA4, 0x14);
    scope.armed = true;
    visitor->package = scope.package;
    scope.package->VisitObjects(&scope.visitor);
    scope.armed = false;
}

void ResetPendingVisitor(void* payload) {
    auto& scope = *static_cast<PendingVisit*>(payload);
    if (scope.armed) {
        scope.armed = false;
        // Native unwind 0x874540 invokes the existing visitor base reset.
        static_cast<volatile PendingVisit::Visitor*>(&scope.visitor)->table =
            NFS_AT(rdata_0089B05C, 8);
    }
}
}  // namespace

void NFS_THISCALL FEPackage::AdvanceFrame(
    FEPackage* package, void* engine, int elapsed) {
    // Native holds both actual argument words before alias-visible package stores.
    asm volatile("" : "+r"(engine), "+r"(elapsed) : : "memory");
    auto* const fields = static_cast<volatile FEPackage*>(package);
    // Native 0x5C1B55 holds the first object before either publication.
    void* const first = fields->field_4c;
    fields->field_30 = engine;
    fields->field_34 = elapsed;
    package->AdvanceObjects(first, elapsed);
    package->VisitPendingObjects();
}

void FEPackage::AdvanceObjects(void* first, int heldElapsed) {
    auto* object = static_cast<ObjectLinks*>(first);
    while (object != nullptr) {
        FEPackage::AdvanceObject(this, reinterpret_cast<FEObject*>(object), heldElapsed);
        // A callback may replace the link: sample it after advancing the object.
        object = static_cast<volatile ObjectLinks*>(object)->next;
    }
}

void FEPackage::VisitPendingObjects() {
    using SignedCount = int __attribute__((may_alias));
    auto* const fields = static_cast<volatile FEPackage*>(this);
    if (*reinterpret_cast<volatile SignedCount*>(&field_b0) > 0) {
        fields->field_b4 = 0u;
        PendingVisit scope;
        scope.package = this;
        platform::RunWithRuntimeCleanup(VisitPending, ResetPendingVisitor, &scope);
    }
}
}  // namespace nfs::frontend
