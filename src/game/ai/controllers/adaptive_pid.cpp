#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/controllers/adaptive_pid.h"
#include "game/ai/original_data/low_rdata.h"
#include "game/time/published_clock_ticks.h"

#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {

using DeleteWindow = void NFS_THISCALL(void*, int);
using ReadTerm = long double NFS_THISCALL(void*, int);


math::AverageWindow* InitializeWindow(math::AverageWindow* window,
                                   unsigned durationBits) {
    return window->Initialize(durationBits, __builtin_bit_cast(unsigned, 45.0f));
}

void DestroyResponse(math::AverageWindow* window) {
    window->Destroy();
}

unsigned BaseVtable() {
    return NFS_AT(adaptivePidBaseTable);
}

long double Term(const AdaptivePidController* controller, int which) {
    void* const receiver = const_cast<AdaptivePidController*>(controller);
    const auto table = *static_cast<ReadTerm***>(receiver);
    return table[1](receiver, which);
}

}  // namespace

struct AdaptivePidController::Lifetime {
    AdaptivePidController* controller;
    volatile int stage;
    void* owner;
    unsigned durationBits;
    void* pendingBlock;
};

void AdaptivePidController::ReleasePending(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    lifetime.stage = 0;
    // Previously published channels are not part of this unwind action.
    if (lifetime.pendingBlock != nullptr) {
        memory::PoolFree(lifetime.pendingBlock, 0x38, nullptr);
    }
}

void AdaptivePidController::UnwindMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage == 1) {
        platform::RunWithRuntimeCleanup(ReleasePending, UnwindMembers, payload);
    }
    if (lifetime.stage == 0) {
        lifetime.stage = -1;
        DestroyResponse(&lifetime.controller->response);
    }
}

void AdaptivePidController::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AdaptivePidController* const controller = lifetime.controller;
    auto& storage = *static_cast<volatile AdaptivePidController*>(controller);
    storage.vtable = BaseVtable();
    InitializeWindow(&controller->response, lifetime.durationBits);
    lifetime.stage = 0;
    storage.owner = lifetime.owner;
    storage.unk_20 = 0x3e4ccccd;
    storage.unk_54 = 0x3f800000;
    for (unsigned index = 0; index < 3; ++index) {
        void* const block = memory::PoolAlloc(0x38, nullptr);
        lifetime.pendingBlock = block;
        lifetime.stage = 1;
        math::AverageWindow* channel = nullptr;
        if (block != nullptr) {
            channel = InitializeWindow(static_cast<math::AverageWindow*>(block),
                                       lifetime.durationBits);
        }
        storage.channels[index] = channel;
        storage.termState[index].unk_00 = 0;
        storage.termState[index].unk_04 = 0x3f800000;
        storage.bounds[index].minimum = __builtin_bit_cast(float, 0xc7c34f80u);
        storage.bounds[index].maximum = __builtin_bit_cast(float, 0x47c34f80u);
        storage.unk_3c[index] = 0x3c23d70a;
        storage.unk_48[index] = 0x3851b717;
        storage.gains[index] = 0.0f;
        lifetime.stage = 0;
    }
    storage.unk_70 = 0;
    lifetime.stage = -1;
}

AdaptivePidController* AdaptivePidController::Initialize(void* owner,
                                                       unsigned durationBits) {
    Lifetime lifetime{this, -1, owner, durationBits, nullptr};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindMembers, &lifetime);
    return this;
}

void AdaptivePidController::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AdaptivePidController* const controller = lifetime.controller;
    auto& storage = *static_cast<volatile AdaptivePidController*>(controller);
    storage.vtable = BaseVtable();
    lifetime.stage = 0;
    for (unsigned index = 0; index < 3; ++index) {
        math::AverageWindow* const channel = storage.channels[index];
        if (channel != nullptr) {
            const auto table = *reinterpret_cast<DeleteWindow***>(channel);
            table[0](channel, 1);
        }
    }
    lifetime.stage = -1;
    DestroyResponse(&controller->response);
}

void AdaptivePidController::Destroy() {
    Lifetime lifetime{this, -1, nullptr, 0, nullptr};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindMembers, &lifetime);
}

math::Calculation AdaptivePidController::Output() const {
    return CalculatePidOutput(const_cast<AdaptivePidController*>(this)->DecisionView());
}

float AdaptivePidController::SaturatedRatio(float divisor) const {
    return CalculatePidRatio(static_cast<const volatile AdaptivePidController*>(this)->response.samples.mean, divisor);
}


AdaptivePidView AdaptivePidController::DecisionView() {
    return {this,
        [](void*) { return *reinterpret_cast<const volatile int*>(NFS_AT(publishedWorldClockTicks)); },
        [](void* context) { return reinterpret_cast<unsigned>(static_cast<volatile AdaptivePidController*>(context)->owner); },
        [](void* context, int index) { return Term(static_cast<AdaptivePidController*>(context), index); },
        unk_20, unk_3c, unk_48, unk_54, termState, gains, channels, unk_70, response, bounds};
}

}  // namespace nfs::ai
