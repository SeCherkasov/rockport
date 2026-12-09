#pragma once
#include "core/original.h"
#include "game/ai/controllers/pid_error.h"
namespace nfs::ai {
using VehicleControlWord = void NFS_THISCALL(void*, unsigned);
struct VehicleControlTail {
    void* receiver;
    VehicleControlWord* const volatile* slot;
};
struct PidPedalState {
    const volatile unsigned& target;
    const volatile unsigned char& reverseSelection;
    const volatile unsigned char& turning;
    volatile unsigned& demand;
    volatile unsigned& previousTarget;
};
struct PidPedalTuning {
    float integral, derivative, error;
};
struct PidPedalSource {
    void* context;
    unsigned (*channels)(void*);
    void* (*controls)(void*);
    void (*gas)(void*, unsigned);
    void (*brake)(void*, unsigned);
    void (*handbrake)(void*, unsigned);
    void (*auxiliary)(void*, unsigned);
    bool (*airborne)(void*);
    bool (*reversing)(void*);
    math::Calculation (*speed)(void*);
    PidError* (*error)(void*);
    VehicleControlTail (*captureBrake)(void*);
};
void UpdatePidPedals(volatile unsigned& step, const PidPedalState&, const PidPedalSource&,
                     const PidPedalTuning&);
void AccumulatePidPedalDemand(PidError&, unsigned error, volatile unsigned& demand, const PidPedalTuning&);
void PublishPidPedals(void* controls, volatile unsigned& step, const PidPedalState&, const PidPedalSource&);
} // namespace nfs::ai
