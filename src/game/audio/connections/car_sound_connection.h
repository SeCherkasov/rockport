#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/sim/connection.h"

namespace nfs::audio {
struct VehicleSoundState;
struct CarServiceFrame;

// WorldConn::Reference storage owned by the connection; +4 is its bound key.
struct CarWorldReference {
    unsigned unk_00;
    unsigned volatile owner;
    const float* volatile position;
    unsigned unk_0c;
};

// CarSoundConn. The factory at 4CC790 allocates 0x28 bytes.
struct CarSoundConn {
    sim::SimConnection base;
    unsigned char unk_10;
    unsigned char volatile registered;
    unsigned char unk_12[2];
    VehicleSoundState* volatile state;
    CarWorldReference reference;

    CarSoundConn* Construct(volatile unsigned& parameterWord);
    void Destroy();
    CarSoundConn* Delete(const volatile unsigned& flags);
    static CarSoundConn* Create(const volatile unsigned& parameterWord);
    unsigned IsReady() const;
    void AssetsLoaded();
    unsigned Release();
    void UpdateState(const volatile unsigned& deltaWord);

private:
    void ResetUnserviced();
    void PublishMotion(CarServiceFrame& frame);
    void PublishWheels(CarServiceFrame& frame);
    void PublishGear(const CarServiceFrame& frame);
    friend struct CarServiceFrame;
};
static_assert(offsetof(CarSoundConn, registered) == 0x11);
static_assert(offsetof(CarSoundConn, state) == 0x14);
static_assert(offsetof(CarSoundConn, reference) == 0x18);
static_assert(offsetof(CarWorldReference, owner) == 4);
static_assert(offsetof(CarWorldReference, position) == 8);
static_assert(sizeof(CarSoundConn) == 0x28);

void* NFS_THISCALL CarSoundConnConstruct_4caef0(void*, void*);
void NFS_THISCALL Destroy_4cc7f0(void*);
void* CreateCarSoundConn_4cc790(void*);
void* NFS_THISCALL DeleteCarSoundConn_4ccec0(void*, unsigned);
void NFS_THISCALL UpdateState_4b15e0(void*, float);
unsigned NFS_THISCALL CarSoundConnIsReady_4b15b0(void*);
unsigned NFS_THISCALL ReleaseCarSoundConn_4cb050(void*);
void NFS_STDCALL CarSoundConn_OnReceive(unsigned);
void CarSoundConn_SetAssetsLoaded(void*);
}
