#include "game/audio/vehicle/nitrous_sound_computation.h"
#include <bit>
namespace nfs::audio {
namespace {
int Clamp(int value, int maximum) { return value < 0 ? 0 : value > maximum ? maximum : value; }
int GatedLow(NitrousSoundRuntime& self, const unsigned* packed) {
    if (packed == nullptr) return 0;
    const bool gate = self.services->VolumeGate();
    const unsigned word = packed[0];
    return gate ? int(word & 0xffffu) : 0;
}
void Publish(NitrousSoundRuntime& self, NitrousVoice* voice, unsigned count) {
    if (voice->inner != nullptr) self.services->Publish(*voice, count);
}
}
void StopNitrousEffect(NitrousSoundRuntime& self) {
    self.levels[1] = 0;
    NitrousVoice* const first = self.effectVoice;
    if (first == nullptr) return;
    first->parameters[3] = 1;
    Publish(self, self.effectVoice, 9);
}
int PlayNitrousEffect(NitrousSoundRuntime& self, volatile unsigned& modeCell) {
    if (self.enabled == 0 || self.services->SoundGate() != 1) return 0;
    const unsigned* const packed = self.services->PackedParameters();
    const int level = packed != nullptr ? int((packed[0] >> 16) & 0x7fff) : 0;
    if (self.effectVoice != nullptr) {
        self.services->ReleaseVoice(self.effectVoice);
        self.effectVoice = nullptr;
    }
    const int gated = GatedLow(self, self.services->PackedParameters());
    const int parameters[9]{Clamp(std::bit_cast<int>(unsigned(modeCell)), 2), level,
        Clamp(gated, 65535), 0, 0, 25000, 0, 32767, 0};
    self.effectVoice = self.services->CreateVoice(NitrousVoiceKind::Effect, parameters, 9);
    modeCell = 0;
    if (self.effectVoice->inner != nullptr) modeCell = self.services->ReadClaims(*self.effectVoice);
    self.levels[1] = self.services->CinematicActive() ? 0 : 32767;
    return 0;
}
void CreateNitrousEngineVoice(NitrousSoundRuntime& self) {
    self.services->Vehicle().engineRequested = 0;
    if (self.engineVoice != nullptr) {
        self.services->ReleaseVoice(self.engineVoice);
        self.engineVoice = nullptr;
    }
    const int parameters[8]{0, 0, 0, 0, 25000, 0, 32767, 0};
    self.engineVoice = self.services->CreateVoice(NitrousVoiceKind::Engine, parameters, 8);
    self.levels[2] = self.services->CinematicActive() ? 0 : 32767;
}
void UpdateNitrousState(NitrousSoundRuntime& self) {
    if (self.outputMode != 2 || self.enabled == 0) return;
    const int current = self.state;
    if (current == 0) {
        if (self.services->EligibleVehicle().active != 0) {
            self.state = 1;
            // The native three-word packet's first word is zero; kind is unread.
            volatile unsigned mode = 0;
            PlayNitrousEffect(self, mode);
            self.fade.Initialize(0, 0x3f800000u, 400, 0);
        }
    } else if (current == 1) {
        if (self.services->EligibleVehicle().active == 0) {
            if (self.effectVoice != nullptr) StopNitrousEffect(self);
            const unsigned from = std::bit_cast<unsigned>(self.fade.value);
            self.fade.Initialize(from, 0, 1000, 0);
            self.state = 0;
        }
    }
    if (self.services->Vehicle().engineRequested != 0 && self.engineVoice == nullptr)
        CreateNitrousEngineVoice(self);
}
void UpdateNitrousVoiceParameters(NitrousSoundRuntime& self) {
    if (self.effectVoice != nullptr) {
        if (self.services->CinematicActive()) self.levels[1] = self.levels[2] = 0;
        NitrousVoice* const node = self.effectVoice;
        const bool hasInner = node->inner != nullptr;
        const int claims = hasInner ? self.services->ReadClaims(*node) : 0;
        if (!hasInner || claims <= 1) {
            if (self.effectVoice != nullptr) self.services->ReleaseVoice(self.effectVoice);
            self.effectVoice = nullptr;
        } else {
            const unsigned* packed = self.services->PackedParameters();
            self.effectVoice->parameters[1] = packed != nullptr ? int((packed[0] >> 16) & 0x7fff) : 0;
            packed = self.services->PackedParameters();
            self.effectVoice->parameters[2] = Clamp(GatedLow(self, packed), 65535);
            packed = self.services->PackedParameters();
            const int pitch = packed != nullptr ? PitchMultiplier(packed[1] >> 16, self.pitchTables) : 0;
            self.effectVoice->parameters[4] = Clamp(pitch, 16384);
            packed = self.services->PackedParameters();
            self.effectVoice->parameters[5] = Clamp(packed != nullptr ? int(packed[2] & 0x7fff) : 0, 25000);
            Publish(self, self.effectVoice, 9);
        }
    }
    NitrousVoice* const node = self.engineVoice;
    if (node == nullptr) return;
    const bool hasInner = node->inner != nullptr;
    const int claims = hasInner ? self.services->ReadClaims(*node) : 0;
    if (!hasInner || claims <= 1) {
        if (self.engineVoice != nullptr) self.services->ReleaseVoice(self.engineVoice);
        self.engineVoice = nullptr;
        return;
    }
    const unsigned* packed = self.services->PackedParameters();
    self.engineVoice->parameters[0] = packed != nullptr ? int(packed[1] & 0x7fff) : 0;
    packed = self.services->PackedParameters();
    self.engineVoice->parameters[1] = Clamp(GatedLow(self, packed), 65535);
    self.engineVoice->parameters[3] = 4096;
    Publish(self, self.engineVoice, 8);
}
void ReleaseNitrousVoices(NitrousSoundRuntime& self) {
    if (self.effectVoice != nullptr) self.services->ReleaseVoice(self.effectVoice);
    NitrousVoice* const second = self.engineVoice;
    self.effectVoice = nullptr;
    if (second != nullptr) self.services->ReleaseVoice(second);
    self.engineVoice = nullptr;
}
}
