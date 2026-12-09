#include "game/sim/service_attachment.h"
#include "core/hook.h"

namespace nfs::sim {

unsigned AttachedSimulationService::AnswerOrUnavailable(
        AttachedSimulationService* service) {
    if (service == nullptr) return ~0u;
    // Query rejects every nonzero closed byte. CloseOnce has its own native
    // equality-to-one rule and does not share this condition.
    if (service->closed != 0u) return ~0u;
    Policy* const callbacks = service->policy;
    return callbacks->query(service);
}

unsigned AttachedSimulationService::IsReady(AttachedSimulationService* service) {
    return AnswerOrUnavailable(service) == 1u ? 1u : 0u;
}

// 6EE9F0 consumes one stack word, independently of the caller's ECX.
__attribute__((force_align_arg_pointer))
unsigned NFS_STDCALL AnswerOpenService(AttachedSimulationService* service) {
    return AttachedSimulationService::AnswerOrUnavailable(service);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006ee9f0, nfs::sim::AnswerOpenService);
NFS_DIAGNOSTIC_CODE(0x006ee9f0, nfs::sim::AnswerOpenService);
