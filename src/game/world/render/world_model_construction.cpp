#include "game/render/geometry/render_pools.h"
#include "game/world/render/world_model_storage.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/world/render/world_model.h"
#include "game/render/models/scene_model.h"

#include "core/original.h"
#include "game/memory/pools/objpool.h"
#include "game/memory/pools/slotpool.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"


namespace nfs::world {
namespace {

using RawWord = unsigned __attribute__((may_alias));

template<class T>
volatile T& Live(T& field) {
    return field;
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct __attribute__((may_alias)) ModelNames {
    unsigned volatile primary;
    unsigned unknown04[2];
    unsigned volatile secondary;
};
struct __attribute__((may_alias)) ModelSelectionPrefix {
    unsigned unknown00;
    unsigned char volatile count;
};
struct __attribute__((may_alias)) ModelSpaceNodePrefix {
    unsigned char unknown00[0xe8];
    unsigned volatile modelCount;
};
struct __attribute__((may_alias)) ModelListLink {
    void* volatile next;
    void* volatile previous;
};
static_assert(offsetof(ModelNames, secondary) == 0xc);
static_assert(offsetof(ModelSelectionPrefix, count) == 4);
static_assert(offsetof(ModelSpaceNodePrefix, modelCount) == 0xe8);

memory::ObjPool* ModelPool() {
    return static_cast<memory::ObjPool*>(
        Global<void* volatile>(::nfs::render::kModelPool.Address()));
}

void* AllocateModel() {
    // 466340 is the cdecl adapter to SlotPool::Allocate (465f70), which
    // includes that pool's expansion/fill behavior, unlike ObjPool::TakeFree.
    return reinterpret_cast<memory::SlotPool*>(ModelPool())->Allocate();
}

void InitializeModel(void* block, unsigned name) {
    auto* const model = static_cast<render::SceneModel*>(block);
    model->ResetBinding();
    model->Initialize(name);
}

void ResetRenderHistory(WorldModel* model) {
    // The original clears the float with MOV, without an x87 operation.
    *reinterpret_cast<RawWord volatile*>(&model->nearestDistance) = 0;
    Live(model->distanceFrame) = 0;
    Live(model->lastRenderedFrame) = 0;
    Live(model->unknown80) = 0;
    Live(model->unknown84) = 0;
}

void ClearSelection(WorldModel* model) {
    Live(model->childMask) = 0;
    Live(model->selectedNode) = 0;
    model->selectionTree = nullptr;
}

void SelectTree(WorldModel* model, void* tree,
                const volatile unsigned& indexCell) {
    if (tree != nullptr) {
        // Capture the original index before reading the table's count byte.
        const unsigned index = indexCell;
        const unsigned count = static_cast<ModelSelectionPrefix*>(tree)->count;
        if (index < count) {
            Live(model->childMask) = 0x00ffffffu;
            Live(model->selectedNode) = index;
            model->selectionTree = tree;
            return;
        }
    }
    ClearSelection(model);
}

void AttachSpaceNode(WorldModel* model, void* node) {
    model->spaceNode = node;
    if (node != nullptr) {
        auto* const space = static_cast<ModelSpaceNodePrefix*>(node);
        const unsigned count = space->modelCount;
        space->modelCount = count + 1u;
    }
}

ModelListLink* ReadTail() {
    return static_cast<ModelListLink*>(static_cast<volatile containers::RingLinks&>(WorldModelRing()).previous);
}

void LinkModel(WorldModel* model, ModelListLink* tail) {
    tail->next = model;
    static_cast<volatile containers::RingLinks&>(WorldModelRing()).previous = model;
    model->previous = tail;
    model->next = &WorldModelRing();
}

unsigned char ReadFlag(const volatile unsigned& cell) {
    return *reinterpret_cast<const volatile unsigned char*>(&cell);
}

// The two allocation states are independent credits: both unwind to -1.
// State 0 owns a saved local; state 1 owns the reused original names cell.
struct ModelAllocationCredit {
    void* volatile firstAllocation;
    const unsigned* volatile* namesCell;
    volatile int stage = -1;
};

void ReleaseAllocation(void* payload) {
    auto& credit = *static_cast<ModelAllocationCredit*>(payload);
    const int stage = credit.stage;
    if (stage < 0) {
        return;
    }
    credit.stage = -1;
    void* const block = stage == 0
        ? credit.firstAllocation
        : const_cast<unsigned*>(*credit.namesCell);
    // Native 405f30 reads the block, then the current pool, and calls 463ca0.
    memory::ObjPool::ReleaseObjectTo(ModelPool(), block);
}

struct NameConstruction {
    ModelAllocationCredit credit;
    WorldModel* model;
    const volatile unsigned* name;
    const void* const volatile* matrix;
    const volatile unsigned* flags;
};

void ConstructFromName(void* payload) {
    auto& frame = *static_cast<NameConstruction*>(payload);
    WorldModel* const model = frame.model;
    void* const allocated = AllocateModel();
    frame.credit.firstAllocation = allocated;
    frame.credit.stage = 0;
    if (allocated != nullptr) {
        const unsigned name = *frame.name;
        InitializeModel(allocated, name);
    }
    Live(model->hasTransform) = 1;
    Live(model->renderInMode3) = 1;
    Live(model->unknown2d) = 1;
    const void* const matrix = *frame.matrix;
    frame.credit.stage = -1;
    model->primaryModel = allocated;
    model->secondaryModel = nullptr;
    ResetRenderHistory(model);
    ClearSelection(model);
    Live(model->unknown2a) = 0;
    model->spaceNode = nullptr;
    if (matrix != nullptr) {
        model->SetMatrix(matrix);
    }
    ModelListLink* const tail = ReadTail();
    const unsigned char flag = ReadFlag(*frame.flags);
    LinkModel(model, tail);
    Live(model->renderLightContext) = flag;
}

void RunNameConstruction(void* payload) {
    ConstructFromName(payload);
    static_cast<NameConstruction*>(payload)->credit.stage = -1;
}

void ReleaseNameConstruction(void* payload) {
    ReleaseAllocation(&static_cast<NameConstruction*>(payload)->credit);
}

struct NamesConstruction {
    ModelAllocationCredit credit;
    WorldModel* model;
    const unsigned* volatile* names;
    const void* const volatile* matrix;
    void* const volatile* node;
    const volatile unsigned* flags;
    bool attached;
};

void ConstructFromNames(void* payload) {
    auto& frame = *static_cast<NamesConstruction*>(payload);
    WorldModel* const model = frame.model;
    void* allocated = AllocateModel();
    frame.credit.firstAllocation = allocated;
    // Native loads this pointer after allocation, including its null result.
    auto* const names = reinterpret_cast<const ModelNames*>(*frame.names);
    frame.credit.stage = 0;
    if (allocated != nullptr) {
        const unsigned primary = names->primary;
        InitializeModel(allocated, primary);
    }
    model->primaryModel = allocated;
    const unsigned secondaryGate = names->secondary;
    frame.credit.stage = -1;
    if (secondaryGate != 0) {
        allocated = AllocateModel();
        // State 1's action reads this actual caller cell, not a saved copy.
        *frame.names = static_cast<const unsigned*>(allocated);
        frame.credit.stage = 1;
        if (allocated != nullptr) {
            const unsigned secondary = names->secondary;
            InitializeModel(allocated, secondary);
        }
        if (!frame.attached) {
            frame.credit.stage = -1;
        }
        model->secondaryModel = allocated;
    } else {
        model->secondaryModel = nullptr;
    }

    if (frame.attached) {
        void* const node = *frame.node;
        ResetRenderHistory(model);
        ClearSelection(model);
        Live(model->hasTransform) = 1;
        Live(model->renderInMode3) = 1;
        Live(model->unknown2a) = 0;
        Live(model->unknown2d) = 1;
        AttachSpaceNode(model, node);
    } else {
        const void* const matrix = *frame.matrix;
        ResetRenderHistory(model);
        ClearSelection(model);
        Live(model->hasTransform) = 1;
        Live(model->renderInMode3) = 1;
        Live(model->unknown2a) = 0;
        Live(model->unknown2d) = 1;
        model->spaceNode = nullptr;
        if (matrix != nullptr) {
            model->SetMatrix(matrix);
        }
    }
    ModelListLink* const tail = ReadTail();
    const unsigned char flag = ReadFlag(*frame.flags);
    LinkModel(model, tail);
    Live(model->renderLightContext) = flag;
}

void RunNamesConstruction(void* payload) {
    ConstructFromNames(payload);
    // 75a400 retains state 1 through publication; success discards its frame.
    static_cast<NamesConstruction*>(payload)->credit.stage = -1;
}

void ReleaseNamesConstruction(void* payload) {
    ReleaseAllocation(&static_cast<NamesConstruction*>(payload)->credit);
}

}  // namespace

WorldModel* WorldModel::InitializeFromName(void* storage,
    const volatile unsigned& name, const void* const volatile& matrix,
    const volatile unsigned& flags) {
    NameConstruction frame;
    frame.model = static_cast<WorldModel*>(storage);
    frame.name = &name;
    frame.matrix = &matrix;
    frame.flags = &flags;
    platform::RunWithRuntimeCleanup(RunNameConstruction,
        ReleaseNameConstruction, &frame);
    return frame.model;
}

WorldModel* WorldModel::InitializeFromNames(void* storage,
    const unsigned* volatile& names, const void* const volatile& matrix,
    const volatile unsigned& flags) {
    NamesConstruction frame;
    frame.model = static_cast<WorldModel*>(storage);
    frame.names = &names;
    frame.credit.namesCell = &names;
    frame.matrix = &matrix;
    frame.flags = &flags;
    frame.attached = false;
    platform::RunWithRuntimeCleanup(RunNamesConstruction,
        ReleaseNamesConstruction, &frame);
    return frame.model;
}

WorldModel* WorldModel::InitializeAttached(void* storage,
    void* const volatile& node, const unsigned* volatile& names,
    const volatile unsigned& flags) {
    NamesConstruction frame;
    frame.model = static_cast<WorldModel*>(storage);
    frame.names = &names;
    frame.credit.namesCell = &names;
    frame.node = &node;
    frame.flags = &flags;
    frame.attached = true;
    platform::RunWithRuntimeCleanup(RunNamesConstruction,
        ReleaseNamesConstruction, &frame);
    return frame.model;
}

WorldModel* WorldModel::InitializeFromTree(void* storage,
    void* const volatile& treeCell, const volatile unsigned& index,
    const volatile unsigned& flags) {
    auto* const model = static_cast<WorldModel*>(storage);
    void* const tree = treeCell;
    model->primaryModel = nullptr;
    model->secondaryModel = nullptr;
    ResetRenderHistory(model);
    SelectTree(model, tree, index);
    Live(model->unknown2a) = 0;
    model->spaceNode = nullptr;
    Live(model->hasTransform) = 1;
    Live(model->renderInMode3) = 1;
    Live(model->unknown2d) = 1;
    ModelListLink* const tail = ReadTail();
    tail->next = model;
    static_cast<volatile containers::RingLinks&>(WorldModelRing()).previous = model;
    model->previous = tail;
    const unsigned char flag = ReadFlag(flags);
    model->next = &WorldModelRing();
    Live(model->renderLightContext) = flag;
    return model;
}

void WorldModel::InitializeAttachedTree(void* storage,
    void* const volatile& nodeCell, const void* const volatile& matrixCell,
    void* const volatile& treeCell, const volatile unsigned& index,
    const volatile unsigned& flags) {
    auto* const model = static_cast<WorldModel*>(storage);
    void* const tree = treeCell;
    // Unlike the other tree constructor, the native leaves +8/+c untouched.
    ResetRenderHistory(model);
    SelectTree(model, tree, index);
    Live(model->hasTransform) = 1;
    Live(model->renderInMode3) = 1;
    Live(model->unknown2d) = 1;
    void* const node = nodeCell;
    Live(model->unknown2a) = 0;
    AttachSpaceNode(model, node);
    const void* const matrix = matrixCell;
    if (matrix != nullptr) {
        model->SetMatrix(matrix);
    }
    ModelListLink* const tail = ReadTail();
    tail->next = model;
    static_cast<volatile containers::RingLinks&>(WorldModelRing()).previous = model;
    model->previous = tail;
    const unsigned char flag = ReadFlag(flags);
    model->next = &WorldModelRing();
    Live(model->renderLightContext) = flag;
}

}  // namespace nfs::world
