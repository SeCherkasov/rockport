#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/packages/fepackage.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
using DestroyArray = void NFS_STDCALL(void*, unsigned, int, void*);

struct ResourceVisit {
    FEPackage* package;
    struct Visitor {
        unsigned table;
        FEPackage* package;
        unsigned* resources;
    } visitor;
    volatile bool armed = false;
};
static_assert(sizeof(ResourceVisit::Visitor) == 0xc);

void ConnectResources(void* payload) {
    auto& scope = *static_cast<ResourceVisit*>(payload);
    auto* const visitor = static_cast<volatile ResourceVisit::Visitor*>(
        &scope.visitor);
    visitor->table = NFS_AT(rdata_008A2CA4, 0x2c);
    scope.armed = true;
    visitor->package = scope.package;
    visitor->resources = &scope.package->field_68;
    scope.package->VisitObjects(&scope.visitor);
    scope.armed = false;
}

void ResetResourceVisitor(void* payload) {
    auto& scope = *static_cast<ResourceVisit*>(payload);
    if (scope.armed) {
        scope.armed = false;
        static_cast<volatile ResourceVisit::Visitor*>(&scope.visitor)->table =
            NFS_AT(rdata_0089B05C, 8);
    }
}

struct MouseBuild {
    FEPackage* package;
    struct Counter {
        unsigned table;
        int count;
    } counter;
    struct Filler {
        unsigned table;
        FEPackage* package;
    } filler;
    void* block;
    volatile int stage = -1;
};
static_assert(sizeof(MouseBuild::Counter) == 8);
static_assert(sizeof(MouseBuild::Filler) == 8);

void UnwindMouseBuild(void* payload);

void ReleaseMouseCredit(void* payload) {
    auto& scope = *static_cast<MouseBuild*>(payload);
    const int stage = scope.stage;
    scope.stage = stage == 0 ? -1 : 0;
    switch (stage) {
    case 2:
        static_cast<volatile MouseBuild::Filler*>(&scope.filler)->table =
            NFS_AT(rdata_0089B05C, 8);
        break;
    case 1:
        ::nfs::memory::runtime::Release(scope.block);
        break;
    case 0:
        static_cast<volatile MouseBuild::Counter*>(&scope.counter)->table =
            NFS_AT(rdata_0089B05C, 8);
        break;
    }
}

void UnwindMouseBuild(void* payload) {
    auto& scope = *static_cast<MouseBuild*>(payload);
    if (scope.stage >= 0) {
        platform::RunWithRuntimeCleanup(
            ReleaseMouseCredit, UnwindMouseBuild, payload);
    }
}

void NFS_THISCALL InitializeMouseState(void* storage) {
    auto* const state = static_cast<volatile PackageMouseState*>(storage);
    state->acrossOffset = 0.0f;
    state->downOffset = 0.0f;
    state->element = nullptr;
    state->downOffset = 0.0f;
    state->acrossOffset = 0.0f;
    state->state = 0;
}

void BuildMouseArray(void* payload) {
    auto& scope = *static_cast<MouseBuild*>(payload);
    auto* const counter = static_cast<volatile MouseBuild::Counter*>(
        &scope.counter);
    counter->table = NFS_AT(rdata_008A2CA4, 0x34);
    scope.stage = 0;
    counter->count = 0;
    scope.package->VisitObjects(&scope.counter);
    const int count = counter->count;
    if (count <= 0) {
        scope.stage = -1;
        return;
    }

    void* const block = memory::runtime::Allocate(
        static_cast<unsigned>(count) * 0x10u + 4u);
    scope.block = block;
    scope.stage = 1;
    PackageMouseState* states;
    if (block != nullptr) {
        states = reinterpret_cast<PackageMouseState*>(
            reinterpret_cast<unsigned>(block) + 4u);
        *static_cast<volatile int*>(block) = count;
        ::nfs::array::ConstructElements(
            states, 0x10, count,
            &InitializeMouseState,
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005b1ab0u));
    } else {
        states = nullptr;
    }
    static_cast<volatile FEPackage*>(scope.package)->mouseStates = states;
    auto* const filler = static_cast<volatile MouseBuild::Filler*>(
        &scope.filler);
    filler->table = NFS_AT(rdata_008A2CA4, 0x3c);
    // Publication is still covered by the allocation credit, then the
    // filling visitor replaces that credit while retaining the counter.
    scope.stage = 2;
    filler->package = scope.package;
    scope.package->VisitObjects(&scope.filler);
    scope.stage = -1;
}
}  // namespace

bool FEPackage::Startup(void* reader) {
    using Load = unsigned char NFS_THISCALL(void*, void*, unsigned, unsigned);
    auto* const fields = static_cast<volatile FEPackage*>(this);
    const unsigned resources = fields->field_68;
    void* const table = *static_cast<void* volatile*>(reader);
    const unsigned first = fields->field_64;
    auto* const load = reinterpret_cast<Load*>(
        static_cast<void* volatile*>(table)[1]);
    const bool loaded = load(reader, this, first, resources) != 0;
    ConnectObjectResources();
    BuildMouseStates();
    return loaded;
}

void FEPackage::ConnectObjectResources() {
    ResourceVisit scope;
    scope.package = this;
    platform::RunWithRuntimeCleanup(
        ConnectResources, ResetResourceVisitor, &scope);
}

void FEPackage::BuildMouseStates() {
    auto* const fields = static_cast<volatile FEPackage*>(this);
    PackageMouseState* const old = fields->mouseStates;
    if (old != nullptr) {
        void* const block = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(old) - 4u);
        const int count = *static_cast<const volatile int*>(block);
        ::nfs::array::DestroyElements(
            old, 0x10, count, reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005b1ab0u)));
        ::nfs::memory::runtime::Release(block);
        fields->mouseStates = nullptr;
        fields->field_b0 = 0;
    }
    MouseBuild scope;
    scope.package = this;
    platform::RunWithRuntimeCleanup(BuildMouseArray, UnwindMouseBuild, &scope);
}

}  // namespace nfs::frontend
