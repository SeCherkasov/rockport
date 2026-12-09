#include "game/input/feedback/device_effect_entry.h"

#include "game/input/feedback/force_effect_parameters.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/input.h"
#include "game/ai/original_data/objects.h"

namespace nfs::input {
namespace {
using RawWord = unsigned __attribute__((may_alias));

// The axis lookup and optional envelope share these native scratch words.
// This finite frame keeps their observed overlap without C++ array overrun.
struct RecreationScratch {
    int directions[3];
    unsigned axes[3];
    unsigned custom[4];
    DeviceEffectEntry* self;
    NativeForceEnvelope envelope;
    unsigned ramp[2];
    NativeForceEffectPacket effect;
    unsigned constant;
    ConditionForceParameters condition;
    PeriodicForceParameters periodic;
    const unsigned* guid;
};
static_assert(sizeof(RecreationScratch) == 0xb0);
static_assert(offsetof(RecreationScratch, envelope) == 0x2c);
static_assert(offsetof(RecreationScratch, effect) == 0x48);
static_assert(offsetof(RecreationScratch, periodic) == 0x9c);
}  // namespace

void DeviceEffectEntry::RecreateFromArgument(const void*& requestArgument) {
    const void* const source =
        static_cast<const void* const volatile&>(requestArgument);
    auto* const request = static_cast<const volatile DeviceEffectRequest*>(source);
    RecreationScratch scratch;
    scratch.ramp[0] = 0u;
    scratch.ramp[1] = 0u;
    scratch.custom[0] = 0u;
    scratch.custom[1] = 0u;
    scratch.custom[2] = 0u;
    scratch.custom[3] = 0u;
    scratch.self = this;
    scratch.constant = 0u;
    scratch.envelope.attackTime = 0u;
    state.request.CopyFrom(static_cast<const DeviceEffectRequest*>(source));
    __builtin_memset(&scratch.effect, 0, sizeof(scratch.effect));
    auto& effect = scratch.effect;
    auto& constant = scratch.constant;
    auto& ramp = scratch.ramp;
    auto& custom = scratch.custom;
    auto& periodic = scratch.periodic;
    auto& condition = scratch.condition;
    effect.duration = request->duration;
    effect.samplePeriod = request->samplePeriod;
    effect.gain = request->gain;
    scratch.guid = OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0xc6));
    scratch.envelope.fadeLevel = 4u;
    scratch.envelope.fadeTime = 8u;
    effect.size = 0x38u;
    effect.flags = 2u;
    const unsigned button = request->triggerButton;
    effect.triggerButton = button == 0xffffffffu ? button : button + 0x30u;
    effect.triggerRepeat = request->triggerRepeat;
    auto& guid = scratch.guid;
    const unsigned* periodicGuid = nullptr;
    const unsigned* conditionGuid = nullptr;
    switch (request->kind) {
    case 0x1:
        constant = request->magnitude;
        effect.typeSpecificBytes = 4;
        effect.typeSpecific = &constant;
        break;
    case 0x2:
        ramp[0] = request->typeWords[0];
        ramp[1] = request->typeWords[1];
        guid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0xb6));
        effect.typeSpecificBytes = 8;
        effect.typeSpecific = ramp;
        break;
    case 0x4:
        periodicGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0xa6));
        break;
    case 0x8:
        periodicGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x96));
        break;
    case 0x10:
        periodicGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x86));
        break;
    case 0x20:
        periodicGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x76));
        break;
    case 0x40:
        periodicGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x66));
        break;
    case 0x100:
        conditionGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x56));
        break;
    case 0x200:
        conditionGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x46));
        break;
    case 0x400:
        conditionGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x36));
        break;
    case 0x800:
        conditionGuid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x26));
        break;
    case 0x1000:
        custom[0] = request->axisCount;
        custom[1] = request->typeWords[1];
        custom[2] = request->typeWords[0];
        custom[3] = request->typeWords[2];
        guid = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_008C03C6, 0x16));
        effect.typeSpecificBytes = 0x10;
        effect.typeSpecific = custom;
        break;
    default:
        break;
    }
    if (periodicGuid != nullptr) {
        guid = periodicGuid;
        effect.typeSpecificBytes = 0x10;
        periodic.magnitude = request->typeWords[0];
        periodic.offset = __builtin_bit_cast(int, request->typeWords[1]);
        periodic.period = request->typeWords[3];
        periodic.phase = request->typeWords[2];
        effect.typeSpecific = &periodic;
    }
    if (conditionGuid != nullptr) {
        guid = conditionGuid;
        condition.offset = __builtin_bit_cast(int, request->typeWords[0]);
        condition.negativeSaturation = request->typeWords[4];
        condition.negativeCoefficient = __builtin_bit_cast(int, request->typeWords[2]);
        condition.positiveSaturation = request->typeWords[3];
        condition.positiveCoefficient = __builtin_bit_cast(int, request->typeWords[1]);
        condition.deadBand = __builtin_bit_cast(int, request->typeWords[5]);
        effect.typeSpecificBytes = 0x18;
        effect.typeSpecific = &condition;
    }

    switch (request->coordinateMode) {
    case 1:
        effect.flags = 0x12;
        break;
    case 2:
        effect.flags = 0x22;
        break;
    case 3:
        effect.flags = 0x42;
        break;
    default:
        break;
    }

    for (unsigned axis = 0; axis != 3u; ++axis) {
        __builtin_memcpy(&scratch.directions[axis],
                         reinterpret_cast<const unsigned char*>(source) +
                             0x34u + axis * 4u,
                         4u);
        __atomic_signal_fence(__ATOMIC_SEQ_CST);
    }
    for (unsigned axis = 0; axis != 3u; ++axis) {
        const unsigned index = request->axes[axis];
        // Native lookup uses raw scaled addressing into the shared scratch,
        // beginning at envelope.attackTime. It has no range guard.
        const unsigned address = reinterpret_cast<unsigned>(&scratch) +
                                 0x34u + index * 4u;
        scratch.axes[axis] = *reinterpret_cast<const volatile RawWord*>(address);
    }
    effect.axisCount = request->axisCount;
    effect.axes = scratch.axes;
    effect.directions = scratch.directions;

    const unsigned attackTime = request->attackTime;
    if (attackTime != 0 || request->fadeTime != 0) {
        const unsigned attackLevel = request->attackLevel;
        scratch.envelope.attackTime = attackTime;
        scratch.envelope.fadeLevel = request->fadeLevel;
        scratch.envelope.fadeTime = request->fadeTime;
        scratch.envelope.size = 0x14u;
        scratch.envelope.attackLevel = attackLevel;
        effect.envelope = &scratch.envelope;
    }

    auto* const fields = static_cast<volatile DeviceEffectEntry*>(this);
    void* const attached = fields->effect;
    bool restart = false;
    if (attached != nullptr) {
        // This reference still addresses the entry's physical stack argument,
        // not a local copy of its original pointer bits.
        platform::input::EffectStatus(
            attached, reinterpret_cast<unsigned*>(&requestArgument));
        const unsigned char status =
            *reinterpret_cast<const volatile unsigned char*>(&requestArgument);
        if ((status & 1u) != 0u) {
            void* const stopping = fields->effect;
            platform::input::StopEffect(stopping);
            fields->state.running = 0u;
            restart = true;
        }
        void* const released = fields->effect;
        platform::input::ReleaseEffect(released);
    }
    void* const sourceDevice = fields->state.device;
    void* const driver = *reinterpret_cast<void* const volatile*>(
        reinterpret_cast<unsigned>(sourceDevice) + 0x468u);
    platform::input::CreateEffect(driver, guid, &effect, &this->effect, nullptr);
    if (restart) {
        const unsigned table = fields->state.vtable;
        using Start = int NFS_THISCALL(void*);
        (*reinterpret_cast<Start* const volatile*>(table + 4u))(this);
    }
}

namespace {

__attribute__((force_align_arg_pointer, noipa))
void RecreateEffectWithCallerWord(DeviceEffectEntry* object, const void** argument) {
    object->RecreateFromArgument(*argument);
}

}  // namespace

void NFS_THISCALL DeviceEffectEntry::RecreateEntry(DeviceEffectEntry*, const void*) {
    // Keep the caller's stack word live across the callbacks in the owner.
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&RecreateEffectWithCallerWord) : "memory");
}

}  // namespace nfs::input
