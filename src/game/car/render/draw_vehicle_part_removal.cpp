#include "game/car/render/draw_vehicle_model_interface.h"
#include "game/memory/legacy/memory.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {

template<class T> T& At(void* storage, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(storage) + offset);
}
using Delete = void NFS_THISCALL(void*, int);

DrawVehicleList& Parts(DrawVehicle::ModelInterface* model) {
    auto* const owner = reinterpret_cast<DrawVehicleResources*>(
        reinterpret_cast<unsigned>(model) - 0x54u);
    return owner->parts;
}
static_assert(offsetof(DrawVehicleResources, parts) +
              offsetof(DrawVehicleList, head) -
              offsetof(DrawVehicleResources, model) == 0x20);
static_assert(offsetof(DrawVehicleResources, parts) +
              offsetof(DrawVehicleList, size) -
              offsetof(DrawVehicleResources, model) == 0x24);

}  // namespace

DrawVehicleEffectNode* DrawVehicle::ModelInterface::FindPart(
    int key, void*& object) {
    auto* const head = reinterpret_cast<DrawVehicleEffectNode*>(Parts(this).head);
    auto* node = head->next;
    while (node != head) {
        object = node->effect;
        // The selected object's key remains a raw DWORD at its +0x58.
        if (At<int>(object, 0x58) == key) return node;
        node = node->next;
    }
    return nullptr;
}

void DrawVehicle::ModelInterface::DeletePartNode(
    DrawVehicleEffectNode* node, void* object) {
    void* const table = *static_cast<void**>(object);
    At<Delete*>(table, 0)(object, 1);
    // The callback may replace the sentinel or alter the held node's links.
    if (node == reinterpret_cast<DrawVehicleEffectNode*>(Parts(this).head)) return;
    node->previous->next = node->next;
    node->next->previous = node->previous;
    ::nfs::memory::FastMemFree(
        ::nfs::memory::kFastMem, node, 0xcu, nullptr);
    --Parts(this).size;
}

// Native IModel slot30 receives ECX and one key word, then returns with RET4.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL DrawVehicle::ModelInterface::RemovePart(
    ModelInterface* model, int key) {
    void* object;
    auto* const node = model->FindPart(key, object);
    if (node != nullptr) model->DeletePartNode(node, object);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b6f20, nfs::car::DrawVehicle::ModelInterface::RemovePart);
NFS_DIAGNOSTIC_CODE(0x006b6f20, nfs::car::DrawVehicle::ModelInterface::RemovePart);
