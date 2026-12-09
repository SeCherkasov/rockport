#include "game/sim/model_attachment_binding.h"
#include "game/sim/attachments.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::sim {
struct ModelAttachmentBinding::Operation {
    ModelAttachmentBinding* binding;
    void* const* object;
    SimAttachments* volatile allocated;
    volatile bool armed;
    bool result;
};
void ModelAttachmentBinding::AttachObject(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    ModelAttachmentBinding* const binding = operation.binding;
    if (binding->attachments == nullptr) {
        auto* const list = static_cast<SimAttachments*>(
            memory::FastMem::Global().Allocate(sizeof(SimAttachments), nullptr));
        operation.allocated = list;
        operation.armed = true;
        if (list != nullptr) {
            const unsigned port = reinterpret_cast<unsigned>(binding);
            void* const owner = port - 0x2cu != 0u ? binding : nullptr;
            SimAttachments::Initialize(list, owner);
        }
        binding->attachments = list;
        operation.armed = false;
    }
    void* const object = *static_cast<void* const volatile*>(operation.object);
    SimAttachments* const list = binding->attachments;
    operation.result = list->Attach(object);
}
void ModelAttachmentBinding::ReleaseUnpublished(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    if (operation.armed) {
        operation.armed = false;
        if (operation.allocated != nullptr)
            memory::FastMem::Global().Free(operation.allocated, sizeof(SimAttachments), nullptr);
    }
}
bool ModelAttachmentBinding::AttachArgument(void* const& object) {
    Operation operation{this, &object, nullptr, false, false};
    platform::RunWithRuntimeCleanup(AttachObject, ReleaseUnpublished, &operation);
    return operation.result;
}
bool ModelAttachmentBinding::Attach(void* object) { return AttachArgument(object); }
}  // namespace nfs::sim
