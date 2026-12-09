#include "game/ai/controllers/simple_adaptive_pid.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {

struct SimpleAdaptivePidController::ErrorConstruction {
    SimpleAdaptivePidController* self;
    const volatile unsigned* capacity;
    const volatile unsigned* derivativeCapacity;
    bool armed;
};

void SimpleAdaptivePidController::ConstructError(void* payload) {
    auto& lifetime = *static_cast<ErrorConstruction*>(payload);
    // Native 0x00409D4E..56 reads fourth, then third, before publishing vptr.
    const unsigned derivativeCapacity = *lifetime.derivativeCapacity;
    const unsigned capacity = *lifetime.capacity;
    const unsigned scaleWord = 0x41f00000u;
    lifetime.armed = true;
    static_cast<volatile AdaptivePidController*>(&lifetime.self->controller)->vtable =
        NFS_AT(rdata_00890DE8, offsetof(copy::Rdata_00890DE8, field_04));
    lifetime.self->error.Initialize(capacity, derivativeCapacity, scaleWord);
    lifetime.armed = false;
}

void SimpleAdaptivePidController::UnwindBase(void* payload) {
    auto& lifetime = *static_cast<ErrorConstruction*>(payload);
    if (lifetime.armed) {
        lifetime.armed = false;
        // Native state0 / funclet0x00867A20 destroys only the completed base.
        lifetime.self->controller.Destroy();
    }
}

SimpleAdaptivePidController* SimpleAdaptivePidController::Initialize(
    void* owner, unsigned durationBits, const unsigned& capacity,
    const unsigned& derivativeCapacity) {
    controller.Initialize(owner, durationBits);
    ErrorConstruction lifetime{this, &capacity, &derivativeCapacity, false};
    platform::RunWithRuntimeCleanup(ConstructError, UnwindBase, &lifetime);
    return this;
}

void SimpleAdaptivePidController::DestroyError(void* storage) {
    static_cast<SimpleAdaptivePidController*>(storage)->error.Destroy();
}

void SimpleAdaptivePidController::DestroyBase(void* storage) {
    static_cast<SimpleAdaptivePidController*>(storage)->controller.Destroy();
}

void SimpleAdaptivePidController::Destroy() {
    static_cast<volatile AdaptivePidController&>(controller).vtable =
        NFS_AT(rdata_00890DE8, offsetof(copy::Rdata_00890DE8, field_04));
    // Match 0x004168A0 on return and 0x00867C10 on unwind: destroy the base once.
    platform::RunWithRuntimeCleanup(DestroyError, DestroyBase, this);
}

void NFS_THISCALL SimpleAdaptivePidController::DestroyEntry(
    SimpleAdaptivePidController* self) {
    self->Destroy();
}

SimpleAdaptivePidController* SimpleAdaptivePidController::DeleteIncoming(
    SimpleAdaptivePidController* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0u && Opaque(self) != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(SimpleAdaptivePidController), nullptr);
    }
    return self;
}

SimpleAdaptivePidController* NFS_THISCALL SimpleAdaptivePidController::DeleteEntry(
    SimpleAdaptivePidController*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteIncoming) : "memory");
}

long double SimpleAdaptivePidController::Term(int index) const {
    const auto& storage = *static_cast<const volatile PidError*>(&error);
    switch (index) {
        case 0:
            return __builtin_bit_cast(float, storage.currentSampleWord);
        case 1:
            return error.Integral();
        case 2:
            return storage.derivativeHistory.mean;
        default:
            return 0.0L;
    }
}

}  // namespace nfs::ai
