#include "game/audio/vehicle/eax_car.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/effects/sfx_object.h"

namespace nfs::audio {
void NFS_THISCALL CreateControls_4f2bb0(void* self);
int NFS_THISCALL RemapPlacedIds_4f2c60(void* self);
namespace {
using Notify = void NFS_THISCALL(void*);
using UpdateLists = void NFS_THISCALL(void*, void*);
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(*static_cast<void**>(object)) + offset);
}
void* Next(void* node) {
    return *reinterpret_cast<void**>(static_cast<unsigned char*>(node) + 4);
}
}  // namespace

void EaxCar::Reset(unsigned mask) {
    static_cast<volatile EaxCar*>(this)->controlMask = mask;
    static_cast<volatile EaxCar*>(this)->activeRecord = nullptr;
    static_cast<volatile EaxCar*>(this)->attached = 0;
    CreateControls_4f2bb0(this);
    RemapPlacedIds_4f2c60(this);
}

void EaxCar::Update(void* stepWord) {
    if (record == nullptr) {
        return;
    }
    Slot<Notify>(this, 0x30)(this);
    // Shared list clock/update provider; preserve the incoming raw stack word.
    CodeAt<UpdateLists>(0x004d91d0u)(this, stepWord);
}

void EaxCar::UpdateControls() {
    if (record == nullptr) {
        return;
    }
    for (void* node = controls; node != nullptr; node = Next(node)) {
        Slot<Notify>(node, 0x28)(node);
    }
}

unsigned NFS_THISCALL EaxCar::Detach(EaxCar*) {
    asm volatile("movl $0,52(%%ecx)\n\tjmp %P[stop]"
        :: [stop] "i"(&SFXObj::StopAll) : "memory");
}

int EaxCar::HandleMessage(int, unsigned, unsigned) {
    return 0;
}

unsigned NFS_THISCALL EaxCar::Kind(const EaxCar* source) {
    return source->kind;
}

void NFS_THISCALL EaxCar::ResetUnkC8(EaxCar* source) {
    source->unk_c8 = 0;
}

int NFS_THISCALL EaxCar::InitializeLimit(EaxCar* source) {
    source->unk_cc = 0x200;
    return 0;
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004afc10, nfs::audio::EaxCar::Kind);
NFS_DIAGNOSTIC_CODE(0x004afc10, nfs::audio::EaxCar::Kind);
NFS_BIND_CODE(0x004d5c60, nfs::audio::EaxCar::ResetUnkC8);
NFS_DIAGNOSTIC_CODE(0x004d5c60, nfs::audio::EaxCar::ResetUnkC8);
NFS_BIND_CODE(0x004d5bc0, nfs::audio::EaxCar::InitializeLimit);
NFS_DIAGNOSTIC_CODE(0x004d5bc0, nfs::audio::EaxCar::InitializeLimit);
