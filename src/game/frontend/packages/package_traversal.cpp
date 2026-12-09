#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
// A traversal prefix, not an allocation or lifecycle definition for FEObject.
struct __attribute__((may_alias)) ObjectLinks {
    unsigned unk_00;
    ObjectLinks* next;
    unsigned char unk_08[0x10];
    unsigned kind;
    unsigned char unk_1c[0x48];
    ObjectLinks* children;
};
static_assert(offsetof(ObjectLinks, kind) == 0x18);
static_assert(offsetof(ObjectLinks, children) == 0x64);

unsigned char VisitObject(void* visitor, void* object) {
    using Visit = unsigned char NFS_THISCALL(void*, void*);
    return (*reinterpret_cast<Visit***>(visitor))[1](visitor, object);
}

struct RenderVisit {
    FEPackage* package;
    struct Visitor {
        unsigned table;
        void* info;
        unsigned word;
    } visitor;
    volatile bool armed = true;
};
static_assert(sizeof(RenderVisit::Visitor) == 0xc);

void VisitRenderObjects(void* payload) {
    auto& scope = *static_cast<RenderVisit*>(payload);
    scope.visitor.info = scope.package->RenderInfo();
    scope.package->VisitObjects(&scope.visitor);
    scope.armed = false;
}

void ResetRenderVisitor(void* payload) {
    auto& scope = *static_cast<RenderVisit*>(payload);
    if (scope.armed) {
        scope.armed = false;
        static_cast<volatile RenderVisit::Visitor*>(&scope.visitor)->table =
            NFS_AT(rdata_0089B05C, 8);
    }
}
}  // namespace

void* FEPackage::RenderInfo() {
    FEPackageData* const record = static_cast<volatile FEPackage*>(this)->data;
    return record != nullptr ? reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(record) + 0x2cu) : nullptr;
}

unsigned char FEPackage::VisitChildren(void* object, void* visitor) {
    auto* const parent = static_cast<volatile ObjectLinks*>(object);
    ObjectLinks* child = parent->children;
    while (child != nullptr) {
        if (VisitObject(visitor, child) == 0) {
            return 0;
        }
        auto* const fields = static_cast<volatile ObjectLinks*>(child);
        if (fields->kind == 5 && VisitChildren(child, visitor) == 0) {
            return 0;
        }
        child = fields->next;
    }
    return 1;
}

unsigned char FEPackage::VisitObjects(void* visitor) {
    auto* node = static_cast<ObjectLinks*>(
        static_cast<volatile FEPackage*>(this)->field_4c);
    while (node != nullptr) {
        if (VisitObject(visitor, node) == 0) {
            return 0;
        }
        auto* const fields = static_cast<volatile ObjectLinks*>(node);
        if (fields->kind == 5 && VisitChildren(node, visitor) == 0) {
            return 0;
        }
        node = fields->next;
    }
    return 1;
}

void FEPackage::VisitRenderBindings() {
    RenderVisit scope;
    scope.package = this;
    scope.visitor.table = NFS_AT(rdata_0089B438, 0x78);
    scope.visitor.word = *OpaqueAt<volatile unsigned>(NFS_AT(bss_0091CFA8));
    platform::RunWithRuntimeCleanup(
        VisitRenderObjects, ResetRenderVisitor, &scope);
}

}  // namespace nfs::frontend
