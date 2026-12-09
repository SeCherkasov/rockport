#pragma once

#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"

namespace nfs::ai {
// Constructs borrowed storage. The native entries keep the physical owner
// argument available until its original capture point; both return storage.
struct PursuitVehicleConstruction {
    static AIVehiclePursuit* NFS_THISCALL Pursuit(AIVehiclePursuit*, void* owner);
    static AIVehicleHelicopter* NFS_THISCALL Helicopter(AIVehicleHelicopter*, void* owner);
    __attribute__((noipa)) static AIVehiclePursuit* BuildPursuit(AIVehiclePursuit*, const volatile unsigned& ownerWord);
    __attribute__((noipa)) static AIVehicleHelicopter* BuildHelicopter(AIVehicleHelicopter*, const volatile unsigned& ownerWord);

private:
    struct State;
    static void BuildPursuitBody(void*);
    static void BuildHelicopterBody(void*);
    static void Unwind(void*);
    static void ReleaseListener(void*);
    static void InitializePursuitFields(AIVehiclePursuit&);
    static void InitializeHelicopterFields(AIVehicleHelicopter&);
};
}  // namespace nfs::ai
