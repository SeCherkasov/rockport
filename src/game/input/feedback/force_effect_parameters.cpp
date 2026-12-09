#include "game/input/feedback/force_effect_bank.h"
#include "game/input/feedback/force_feedback_constants.h"
#include "game/input/diagnostics/input_diagnostics.h"

#include "core/fill.h"
#include "core/original.h"
#include "platform/input.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::input {

int ForceEffectBank::CreateCondition(
    int channel, int effect, void* const* holder,
    ConditionEffectParameters parameters, const void* identity) {
    void* volatile& slot = Effect(channel, effect);
    int result = 0;
    if (slot != nullptr) {
        Unload(channel, effect, const_cast<void**>(holder));
    }

    void* const device = *static_cast<void* const volatile*>(holder);
    if (device != nullptr) {
        ConditionForceParameters conditions[2] = {
            parameters.condition,
            {0, 0x1f40, 0x1f40, 0x1f40u, 0x1f40u, 0x1f4},
        };
        NativeForceEffectPacket packet;
        ::nfs::ZeroWordsBlock(&packet, 14u);
        packet.size = 0x38u;
        packet.flags = parameters.settings.flags;
        packet.duration = parameters.settings.duration;
        packet.samplePeriod = parameters.settings.samplePeriod;
        packet.gain = parameters.settings.gain;
        packet.triggerButton = parameters.settings.triggerButton;
        packet.triggerRepeat = parameters.settings.triggerRepeat;
        packet.axisCount = parameters.settings.axisCount;
        packet.axes = parameters.settings.axes;
        packet.directions = parameters.settings.directions;
        packet.envelope = nullptr;
        packet.typeSpecificBytes = parameters.settings.axisCount * 0x18u;
        packet.typeSpecific = conditions;
        packet.startDelay = parameters.startDelay;

        result = ::nfs::platform::input::CreateEffect(
            device, identity, &packet, const_cast<void**>(&slot), nullptr);
        if (result < 0) {
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                "ERROR: Failed to create condition effect on channel %d\n", channel);
            return result;
        }
    }

    if (slot == nullptr) {
        return std::bit_cast<int>(0x80004005u);
    }
    return result;
}

int ForceEffectBank::CreatePeriodic(
    int channel, int effect, void* const* holder,
    PeriodicEffectParameters parameters, const void* identity) {
    void* volatile& slot = Effect(channel, effect);
    int result = 0;
    if (slot != nullptr) {
        Unload(channel, effect, const_cast<void**>(holder));
    }

    void* const device = *static_cast<void* const volatile*>(holder);
    if (device != nullptr) {
        NativeForceEnvelope envelope = {
            0x14u, parameters.envelope.attackLevel, parameters.envelope.attackTime,
            parameters.envelope.fadeLevel, parameters.envelope.fadeTime,
        };
        NativeForceEffectPacket packet;
        ::nfs::ZeroWordsBlock(&packet, 14u);
        packet.size = 0x38u;
        packet.flags = parameters.settings.flags;
        packet.duration = parameters.settings.duration;
        packet.samplePeriod = parameters.settings.samplePeriod;
        packet.gain = parameters.settings.gain;
        packet.triggerButton = parameters.settings.triggerButton;
        packet.triggerRepeat = parameters.settings.triggerRepeat;
        packet.axisCount = parameters.settings.axisCount;
        packet.axes = parameters.settings.axes;
        packet.directions = parameters.settings.directions;
        packet.envelope = &envelope;
        packet.typeSpecificBytes = 0x10u;
        packet.typeSpecific = &parameters.periodic;
        packet.startDelay = parameters.startDelay;

        result = ::nfs::platform::input::CreateEffect(
            device, identity, &packet, const_cast<void**>(&slot), nullptr);
        if (result < 0) {
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                reinterpret_cast<const char*>(NFS_AT(rdata_008AFE50)), channel);
            return result;
        }
    }

    if (slot == nullptr) {
        return std::bit_cast<int>(0x80004005u);
    }
    return result;
}

int ForceEffectBank::SetCondition(
    int channel, int effect, ConditionEffectParameters parameters) {
    void* volatile& slot = Effect(channel, effect);
    if (slot == nullptr) {
        return 0;
    }

    ConditionForceParameters conditions[2] = {
        parameters.condition,
        {0, 0x1f40, 0x1f40, 0x1f40u, 0x1f40u, 0x1f4},
    };
    NativeForceEffectPacket packet;
    ::nfs::ZeroWordsBlock(&packet, 14u);
    packet.size = 0x38u;
    packet.flags = parameters.settings.flags;
    packet.duration = parameters.settings.duration;
    packet.samplePeriod = parameters.settings.samplePeriod;
    packet.gain = parameters.settings.gain;
    packet.triggerButton = parameters.settings.triggerButton;
    packet.triggerRepeat = parameters.settings.triggerRepeat;
    packet.axisCount = parameters.settings.axisCount;
    packet.axes = parameters.settings.axes;
    packet.directions = parameters.settings.directions;
    packet.envelope = nullptr;
    packet.typeSpecificBytes = parameters.settings.axisCount * 0x18u;
    packet.typeSpecific = conditions;
    packet.startDelay = parameters.startDelay;

    // Native 6cad72 reloads the effect after constructing the packet.
    void* const currentEffect = slot;
    const int result = ::nfs::platform::input::SetEffectParameters(
        currentEffect, &packet, 0x140u);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            ::nfs::input::ConditionUpdateErrorFormat(), channel);
    }
    return result;
}

int ForceEffectBank::SetPeriodic(
    int channel, int effect, PeriodicEffectParameters parameters) {
    void* volatile& slot = Effect(channel, effect);
    if (slot == nullptr) {
        return 0;
    }

    NativeForceEnvelope envelope = {
        0x14u, parameters.envelope.attackLevel, parameters.envelope.attackTime,
        parameters.envelope.fadeLevel, parameters.envelope.fadeTime,
    };
    // Native 6d96b1 captures the effect before clearing/building the packet.
    void* const currentEffect = slot;
    NativeForceEffectPacket packet;
    ::nfs::ZeroWordsBlock(&packet, 14u);
    packet.size = 0x38u;
    packet.flags = parameters.settings.flags;
    packet.duration = parameters.settings.duration;
    packet.samplePeriod = parameters.settings.samplePeriod;
    packet.gain = parameters.settings.gain;
    packet.triggerButton = parameters.settings.triggerButton;
    packet.triggerRepeat = parameters.settings.triggerRepeat;
    packet.axisCount = parameters.settings.axisCount;
    packet.axes = parameters.settings.axes;
    packet.directions = parameters.settings.directions;
    packet.envelope = &envelope;
    packet.typeSpecificBytes = 0x10u;
    packet.typeSpecific = &parameters.periodic;
    packet.startDelay = parameters.startDelay;

    const int result = ::nfs::platform::input::SetEffectParameters(
        currentEffect, &packet, 0x140u);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFE88)), channel);
    }
    return result;
}

int ForceEffectBank::CreateConstant(
    int channel, int effect, void* const* holder,
    ConstantEffectParameters parameters, const void* identity) {
    void* volatile& slot = Effect(channel, effect);
    int result = 0;
    if (slot != nullptr) {
        Unload(channel, effect, const_cast<void**>(holder));
    }

    void* const device = *static_cast<void* const volatile*>(holder);
    if (device != nullptr) {
        NativeForceEnvelope envelope = {
            0x14u, parameters.envelope.attackLevel, parameters.envelope.attackTime,
            parameters.envelope.fadeLevel, parameters.envelope.fadeTime,
        };
        NativeForceEffectPacket packet;
        ::nfs::ZeroWordsBlock(&packet, 14u);
        packet.size = 0x38u;
        packet.flags = parameters.settings.flags;
        packet.duration = parameters.settings.duration;
        packet.samplePeriod = parameters.settings.samplePeriod;
        packet.gain = parameters.settings.gain;
        packet.triggerButton = parameters.settings.triggerButton;
        packet.triggerRepeat = parameters.settings.triggerRepeat;
        packet.axisCount = parameters.settings.axisCount;
        packet.axes = parameters.settings.axes;
        packet.directions = parameters.settings.directions;
        packet.envelope = &envelope;
        packet.typeSpecificBytes = 4u;
        packet.typeSpecific = &parameters.magnitude;
        packet.startDelay = parameters.startDelay;

        result = ::nfs::platform::input::CreateEffect(
            device, identity, &packet, const_cast<void**>(&slot), nullptr);
        if (result < 0) {
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                "ERROR: Failed to create constant effect on channel %d\n", channel);
            return result;
        }
    }

    if (slot == nullptr) {
        return std::bit_cast<int>(0x80004005u);
    }
    return result;
}

int ForceEffectBank::SetConstant(
    int channel, int effect, ConstantEffectParameters parameters) {
    void* volatile& slot = Effect(channel, effect);
    if (slot == nullptr) {
        return 0;
    }

    NativeForceEnvelope envelope = {
        0x14u, parameters.envelope.attackLevel, parameters.envelope.attackTime,
        parameters.envelope.fadeLevel, parameters.envelope.fadeTime,
    };
    // Native 6ca9bc captures the effect before clearing/building the packet.
    void* const currentEffect = slot;
    NativeForceEffectPacket packet;
    ::nfs::ZeroWordsBlock(&packet, 14u);
    packet.size = 0x38u;
    packet.flags = parameters.settings.flags;
    packet.duration = parameters.settings.duration;
    packet.samplePeriod = parameters.settings.samplePeriod;
    packet.gain = parameters.settings.gain;
    packet.triggerButton = parameters.settings.triggerButton;
    packet.triggerRepeat = parameters.settings.triggerRepeat;
    packet.axisCount = parameters.settings.axisCount;
    packet.axes = parameters.settings.axes;
    packet.directions = parameters.settings.directions;
    packet.envelope = &envelope;
    packet.typeSpecificBytes = 4u;
    packet.typeSpecific = &parameters.magnitude;
    packet.startDelay = parameters.startDelay;

    const int result = ::nfs::platform::input::SetEffectParameters(
        currentEffect, &packet, 0x140u);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            "ERROR: Failed to update constant force on channel %d\n", channel);
    }
    return result;
}


int ForceEffectBank::CreateRamp(
    int channel, int effect, void* const* holder,
    RampEffectParameters parameters, const void* identity) {
    void* volatile& slot = Effect(channel, effect);
    int result = 0;
    if (slot != nullptr) {
        Unload(channel, effect, const_cast<void**>(holder));
    }

    void* const device = *static_cast<void* const volatile*>(holder);
    if (device != nullptr) {
        NativeForceEffectPacket packet;
        ::nfs::ZeroWordsBlock(&packet, 14u);
        packet.size = 0x38u;
        packet.flags = parameters.settings.flags;
        packet.duration = parameters.settings.duration;
        packet.samplePeriod = parameters.settings.samplePeriod;
        packet.gain = parameters.settings.gain;
        packet.triggerButton = parameters.settings.triggerButton;
        packet.triggerRepeat = parameters.settings.triggerRepeat;
        packet.axisCount = parameters.settings.axisCount;
        packet.axes = parameters.settings.axes;
        packet.directions = parameters.settings.directions;
        packet.envelope = nullptr;
        packet.typeSpecificBytes = 8u;
        packet.typeSpecific = &parameters.ramp;
        packet.startDelay = parameters.startDelay;

        result = ::nfs::platform::input::CreateEffect(
            device, identity, &packet, const_cast<void**>(&slot), nullptr);
        if (result < 0) {
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                reinterpret_cast<const char*>(NFS_AT(rdata_008AFDE8)), channel);
            return result;
        }
    }

    if (slot == nullptr) {
        return std::bit_cast<int>(0x80004005u);
    }
    return result;
}

int ForceEffectBank::SetRamp(
    int channel, int effect, RampEffectParameters parameters) {
    void* volatile& slot = Effect(channel, effect);
    if (slot == nullptr) {
        return 0;
    }

    // The second native slot read precedes packet clearing, as for SetPeriodic.
    void* const currentEffect = slot;
    NativeForceEffectPacket packet;
    ::nfs::ZeroWordsBlock(&packet, 14u);
    packet.size = 0x38u;
    packet.flags = parameters.settings.flags;
    packet.duration = parameters.settings.duration;
    packet.samplePeriod = parameters.settings.samplePeriod;
    packet.gain = parameters.settings.gain;
    packet.triggerButton = parameters.settings.triggerButton;
    packet.triggerRepeat = parameters.settings.triggerRepeat;
    packet.axisCount = parameters.settings.axisCount;
    packet.axes = parameters.settings.axes;
    packet.directions = parameters.settings.directions;
    packet.envelope = nullptr;
    packet.typeSpecificBytes = 8u;
    packet.typeSpecific = &parameters.ramp;
    packet.startDelay = parameters.startDelay;

    const int result = ::nfs::platform::input::SetEffectParameters(
        currentEffect, &packet, 0x140u);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFE1C)), channel);
    }
    return result;
}

}  // namespace nfs::input
