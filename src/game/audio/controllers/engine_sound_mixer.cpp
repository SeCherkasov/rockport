#if defined(__x86_64__)
#include "game/audio/controllers/engine_sound_controller.h"
namespace nfs::audio {
void EngineSoundController::UpdateTorque() { UpdateEngineSoundTorque(*this); }
void EngineSoundController::UpdateVolume() { UpdateEngineSoundVolume(*this); }
bool EngineSoundController::IsQuiet() { return EngineSoundIsQuiet(*this); }
void EngineSoundController::StartCountdown() { countdown = .7f; rollingStart = 0; }
void EngineSoundController::PublishMixerOutput() { vehicle->mixerFeedback = vehicle->normalizedTorque; }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/controllers/engine_sound_detail.h"
namespace nfs::audio {
using namespace enginedetail;
void EngineSoundController::UpdateTorque() {
    auto* self = this; Hold(self);
    void* unit = self->settings;
    const int state = unit != nullptr ? At<int>(unit, 0x38) : 0;
    if (unit != nullptr && state != 0) self->torqueSamples.Flush(RawWord(unit, 0x80));
    else {
        void* other = self->stateSource;
        if (At<int>(other, 0x84) != 0) self->torqueSamples.Flush(RawWord(other, 0x7c));
        else self->torqueSamples.Record(RawWord(self->base.car, 0x60));
    }
    Slot<TickFn>(&self->torqueSamples, 4)(&self->torqueSamples);
    const long double sum = Wide(self->torqueLfo) + self->torqueSamples.mean;
    self->torque = sum;
    self->smoothedTorque = sum * NFS_OBJ(earlySharedFloat0p05) +
                          Wide(self->smoothedTorque) * NFS_OBJ(sharedFloat0p95);
}
void EngineSoundController::UpdateVolume() {
    auto* self = this; Hold(self);
    void* block = self->settings;
    self->volume = 0x7fff;
    if (At<int>(block, 0x38) != 0) {
        const int turned = math::IntegerConversion::ToInt32(Wide(At<float>(block, 0xb8)) * NFS_OBJ(rdata_00896C58));
        self->volume = __builtin_bit_cast(int, 0x7fffu - static_cast<unsigned>(turned));
    }
    const int lfo = math::IntegerConversion::ToInt32(Wide(self->filterLfo));
    self->volume = __builtin_bit_cast(int, static_cast<unsigned>(self->volume) + static_cast<unsigned>(lfo));
}
void EngineSoundController::StartCountdown() {
    StoreWord(&countdown, 0, 0x3f333333u);
    rollingStart = 0;
}
int EngineSoundController::MapSource(unsigned kind) {
    switch(kind) { case 0: return 2; case 1: return 3; case 2: return 0; case 3: return 7; default: return -1; }
}
void EngineSoundController::KeepSource(void* record) {
    void* answer = Slot<void* NFS_THISCALL(void*)>(record, 4)(record);
    switch((At<int>(answer, 0) >> 4) & 0xfff) {
        case 0: unk_30 = record; break; case 2: settings = record; break;
        case 3: stateSource = record; break; case 7: sound = record; break; default: break;
    }
}
bool EngineSoundController::IsQuiet() {
    if (At<unsigned>(At<void*>(base.owner, 0x34), 0x228) != 0) return false;
    if (At<unsigned>(stateSource, 0x84) != 0) return false;
    return !(Slot<RateFn>(this, 0x44)(this) > NFS_OBJ(rdata_00896440));
}
void EngineSoundController::Attach(unsigned* source) {
    base.AttachSource(source);
    void* car = base.car;
    listenerKind = Slot<QueryFn>(car, 0x40)(car);
}
}  // namespace nfs::audio

#endif
