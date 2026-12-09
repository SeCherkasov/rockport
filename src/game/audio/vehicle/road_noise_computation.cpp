#include "game/audio/vehicle/road_noise_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/vehicle/road_noise_construction.h"
#include <bit>
namespace nfs::audio {
namespace {
using Number = math::Calculation;
Number Operand(float value) { volatile float stored=value; return stored; }
int Clamp(int value, int top) { return value < 0 ? 0 : value > top ? top : value; }
int Product(int a, int b) { return std::bit_cast<int>(unsigned(a) * unsigned(b)) >> 15; }
template<class Real> Number Round(Number value) { return math::RoundCalculation<Real>(value); }
template<class Real> float Speed(const float* v) {
    const Number x = v[0], y = v[1], z = v[2];
    const Number sum = Round<Real>(Round<Real>(Round<Real>(x*x) + Round<Real>(y*y)) + Round<Real>(z*z));
    return math::StoreCalculation32(Round<Real>(Round<Real>(SquareRoot(sum)) * Operand(0x1.1e55bp+1f)));
}
template<class Real> Number PairLength(float a, float b, float ceiling) {
    Number length = Round<Real>(Round<Real>(SquareRoot(Round<Real>(Round<Real>(Number(b)*b) + Round<Real>(Number(a)*a)))) * Operand(0x1.47ae14p-7f));
    const Number limit=Operand(ceiling);
    if (length > limit) length = limit;
    return length;
}
template<class Real> Number HalfSum(float head, float tail, float scale, float ceiling) {
    Number value = Round<Real>(Round<Real>(Round<Real>(Number(head) + tail) * Number(0.5f)) * Operand(scale));
    const Number limit=Operand(ceiling);
    if (value > limit) value = limit;
    return value;
}
int PackedLevel(const unsigned* table, int index) { return (std::bit_cast<int>(table[index >> 1]) >> ((index & 1) << 4)) & 0x7fff; }
int PackedPitch(RoadNoiseRuntime& self, const unsigned* table, int side) {
    if (!table) return 0;
    const int word = std::bit_cast<int>(static_cast<const volatile unsigned*>(table)[side >> 1]);
    return self.services->PanEnabled() ? (word >> ((side & 1) << 4)) & 0xffff : 0;
}
struct TerrainPair {
    RoadNoiseServices& services;
    int wheel;
    bool compareKinds;
    RoadNoiseTerrain* current = nullptr;
    RoadNoiseTerrain* previous = nullptr;
    volatile unsigned completed = 0;
    bool changed = false;
};
void ReleaseCurrent(void* payload) {
    auto& pair = *static_cast<TerrainPair*>(payload);
    if (pair.completed == 1) { pair.completed = 0; pair.services.ReleaseTerrain(pair.current); }
}
void ReleasePrevious(void* payload) { auto& pair = *static_cast<TerrainPair*>(payload); pair.services.ReleaseTerrain(pair.previous); }
void ReleasePair(void* payload) {
    auto& pair = *static_cast<TerrainPair*>(payload);
    if (pair.completed == 2) { pair.completed = 1; platform::RunWithRuntimeCleanup(ReleasePrevious, ReleaseCurrent, payload); }
    else ReleaseCurrent(payload);
}
void ReadPair(void* payload) {
    auto& pair = *static_cast<TerrainPair*>(payload);
    pair.current = pair.services.BindTerrain(pair.wheel, false); pair.completed = 1;
    pair.previous = pair.services.BindTerrain(pair.wheel, true); pair.completed = 2;
    if (pair.compareKinds) {
        const unsigned* current = pair.current->Word(0x2907c135u);
        const unsigned* previous = pair.previous->Word(0x2907c135u);
        pair.changed = *current != *previous;
    } else {
        const unsigned previous = pair.previous->Key();
        pair.changed = pair.current->Key() != previous;
    }
    ReleasePair(payload);
}
bool TerrainChanged(RoadNoiseRuntime& self, int wheel) {
    TerrainPair pair{*self.services, wheel, false};
    platform::RunWithRuntimeCleanup(ReadPair, ReleasePair, &pair);
    if (!pair.changed) return false;
    pair.compareKinds = true;
    platform::RunWithRuntimeCleanup(ReadPair, ReleasePair, &pair);
    return pair.changed;
}
int TransitionKind(RoadNoiseRuntime& self, int wheel, bool previous) {
    struct Work { RoadNoiseServices& services; RoadNoiseTerrain* terrain; volatile bool armed; int result; };
    Work work{*self.services, nullptr, false, 0};
    struct Arguments { Work& work; int wheel; bool previous; } arguments{work, wheel, previous};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& args = *static_cast<Arguments*>(payload); auto& work = args.work;
        work.terrain = work.services.BindTerrain(args.wheel, args.previous); work.armed = true;
        work.result = std::bit_cast<int>(*work.terrain->Word(args.previous ? 0xcdf83544u : 0xb4c1b2cfu));
        work.armed = false; work.services.ReleaseTerrain(work.terrain);
    }, [](void* payload) { auto& work = static_cast<Arguments*>(payload)->work;
        if (work.armed) { work.armed = false; work.services.ReleaseTerrain(work.terrain); }
    }, &arguments);
    return work.result;
}
bool Skid(const RoadNoiseSkids& skid, unsigned a, unsigned b, unsigned char kind) {
    return (skid.state[a][0] == kind && skid.state[a][1] != kind) ||
           (skid.state[b][0] == kind && skid.state[b][1] != kind);
}
}
void GenerateRoadNoiseParameters(RoadNoiseRuntime& self) {
    math::WithPrecision([&]<class Real>() {
        const float speed = Speed<Real>(self.services->Velocity());
        const Number keyed = math::InterpolateKeyedTable(self.speedGraph, speed);
        const int gain = Product(math::IntegerConversion::ToInt32(keyed), 0x7fff);
        const Number weight = gain;
        auto pairs = self.services->Wheels();
        Number first = Round<Real>(Round<Real>(Round<Real>(PairLength<Real>(pairs.middle[0], pairs.middle[1], 0x1.333334p-3f) + 1) * weight) * Operand(0x1.19999ap+0f));
        float firstLevel = math::StoreCalculation32(first);
        Number second = Round<Real>(Round<Real>(PairLength<Real>(pairs.end[0], pairs.end[1], 0x1.333334p-3f) + 1) * weight);
        second = Round<Real>(second * Round<Real>(HalfSum<Real>(pairs.magnitudes[3], pairs.magnitudes[0], 0x1.99999ap-4f, 0x1.99999ap-4f) + 1));
        float secondLevel = math::StoreCalculation32(second);
        if (second > 32000) secondLevel = 32000;
        if (firstLevel > 32000) firstLevel = 32000;
        const float settled = self.gainCurve->Sample(std::bit_cast<unsigned>(speed));
        pairs = self.services->Wheels();
        Number third = Round<Real>(Number(settled) * Round<Real>(PairLength<Real>(pairs.end[0], pairs.end[1], 0x1.99999ap-3f) + 1));
        third = Round<Real>(third * Round<Real>(HalfSum<Real>(pairs.magnitudes[3], pairs.magnitudes[0], 0x1.333334p-3f, 0x1.333334p-3f) + 1));
        float thirdLevel = math::StoreCalculation32(third);
        if (third > 6000) thirdLevel = 6000;
        Number fourth = Round<Real>(Round<Real>(PairLength<Real>(pairs.middle[0], pairs.middle[1], 0x1.99999ap-3f) + 1) * Number(settled));
        fourth = Round<Real>(fourth * Round<Real>(HalfSum<Real>(pairs.magnitudes[2], pairs.magnitudes[1], 0x1.333334p-3f, 0x1.333334p-3f) + 1));
        if (fourth > 6000) fourth = 6000;
        self.levels->endLevel = math::IntegerConversion::ToInt32(secondLevel);
        self.levels->middleLevel = math::IntegerConversion::ToInt32(firstLevel);
        self.levels->endRate = math::IntegerConversion::ToInt32(thirdLevel);
        self.levels->middleRate = math::IntegerConversion::ToInt32(fourth);
    });
}
int RoadNoiseLevelIndex(unsigned mode) {
    switch(mode) { case 0:return 5;case 1:return 6;case 2:return 7;case 3:return 8;case 4:return 9;case 7:return 11;case 8:return 12;default:return 10; }
}
void PlayRoadNoiseSurface(RoadNoiseRuntime& self, int mode, int side) {
    if (auto* held = self.surfaceVoices[side]) self.services->ReleaseVoice(held);
    if (void* held = self.surfaceLoops[side]) self.services->ReleaseLoop(held);
    if (mode >= 8) { self.surfaceLoops[side] = self.services->CreateLoop(0x4b41dec8u); return; }
    self.services->Announce();
    RoadNoiseVoice* const node = self.services->AllocateVoice();
    void* inner;
    road_noise_detail::Construct(node, [&] {
        if (node) {
            const int parameters[11]{Clamp(mode,15),0,0x1000,0,0,0,0,0x61a8,0,0x7fff,0};
            for (unsigned i=0;i!=11;++i) static_cast<volatile int*>(node->parameters)[i]=parameters[i];
            self.services->BuildVoice(*node,false);
        }
        self.surfaceVoices[side]=node;
        inner=node->handle;
    }, [&](void* allocation) {self.services->FreeVoice(static_cast<RoadNoiseVoice*>(allocation));});
    if (inner) self.services->Claims(*node);
}
void PlayRoadNoiseTransition(RoadNoiseRuntime& self, int mode, int side) {
    math::WithPrecision([&]<class Real>() {
        const float speed = Speed<Real>(self.services->Velocity());
        const unsigned selector = unsigned(mode);
        const int scale = Product(selector == 2 ? 0x5fb4 : selector == 0 || selector == 1 ? 0x2ee0 : 0x7fff, 0x7fff);
        const unsigned* packed = self.services->Parameters();
        const int selected = !packed ? 0 : int(mode == 2 ? (packed[6] >> 16) & 0x7fff : mode == 3 ? packed[7] & 0x7fff : packed[1] & 0x7fff);
        const int level = Product(selected, scale);
        self.transitionLevels[side] = level;
        const int pitch = math::IntegerConversion::ToInt32(self.pitchCurve->Sample(std::bit_cast<unsigned>(speed)));
        self.services->Announce();
        if (auto* held = self.transitionVoices[side]) self.services->ReleaseVoice(held);
        RoadNoiseVoice* const node = self.services->AllocateVoice();
        road_noise_detail::Construct(node, [&] {
        if (node) {
        packed = self.services->Parameters();
        const int trailing = packed ? int((packed[7] >> 16) & 0x7fff) : 0;
        int pan = 0;
        if (packed) {
            const unsigned word = static_cast<const volatile unsigned*>(packed)[0];
            if (self.services->PanEnabled()) pan = int((word >> (side != 0 ? 16 : 0)) & 0xffff);
        }
        const int parameters[11]{Clamp(mode,15),Clamp(level,0x7fff),Clamp(pitch,0x1fff),Clamp(pan,0xffff),1,0,0,0x61a8,0,0x7fff,Clamp(trailing,0x7fff)};
        for (unsigned i=0;i!=11;++i) static_cast<volatile int*>(node->parameters)[i]=parameters[i];
        self.services->BuildVoice(*node,true);
        }
        self.transitionVoices[side]=node;
        }, [&](void* allocation) {self.services->FreeVoice(static_cast<RoadNoiseVoice*>(allocation));});
    });
}
void UpdateRoadNoise(RoadNoiseRuntime& self) {
    *self.services->Output() = 0;
    for (int side = 0; side != 2; ++side) {
        const auto wheels = self.services->Wheels();
        auto& terrain = self.services->Surface(side);
        auto& last = self.services->Surface(side + 2);
        const bool enabled = (side == 0 ? *wheels.endActive : *wheels.middleActive) != 0;
        const int level = side == 0 ? self.levels->endLevel : self.levels->middleLevel;
        const int rate = side == 0 ? self.levels->endRate : self.levels->middleRate;
        const auto skid = self.services->Skids();
        const bool skidOne = Skid(skid, side == 0 ? 0 : 1, side == 0 ? 3 : 2, 1);
        const bool skidTwo = Skid(skid, side == 0 ? 0 : 1, side == 0 ? 3 : 2, 2);
        int changedWheel = -1;
        for (int wheel = side == 0 ? 0 : 1; wheel <= (side == 0 ? 3 : 2); wheel += side == 0 ? 3 : 1)
            if (TerrainChanged(self, wheel)) changedWheel = wheel;
        const unsigned lastCollection = last.Key();
        if (lastCollection != terrain.Key()) {
            if (self.surfaceKinds[side] == *terrain.Word(0x2907c135u)) return;
            self.surfaceKinds[side] = *terrain.Word(0x2907c135u);
            *self.services->Output() = 0x7fff;
            const int kind = std::bit_cast<int>(self.surfaceKinds[side]);
            if (kind != -1) PlayRoadNoiseSurface(self, kind, side);
            else { if (auto* voice = self.surfaceVoices[side]) self.services->ReleaseVoice(voice); self.surfaceVoices[side] = nullptr; }
        }
        if (enabled && changedWheel != -1) {
            const int into = TransitionKind(self, changedWheel, false);
            const int outOf = TransitionKind(self, changedWheel, true);
            if (outOf != 4 && into != 4) {
                if (into != -1) PlayRoadNoiseTransition(self, into, side);
                else if (outOf != -1) PlayRoadNoiseTransition(self, outOf, side);
            }
        }
        if (skidOne) PlayRoadNoiseTransition(self, 2, side);
        if (skidTwo) PlayRoadNoiseTransition(self, 3, side);
        const int index = RoadNoiseLevelIndex(self.surfaceKinds[side]);
        const unsigned* table = self.services->Parameters();
        int volume = Product(table ? PackedLevel(table, index) : 0, level);
        if (!enabled) volume = 0;
        if (auto* voice = self.surfaceVoices[side]) {
            voice->parameters[1] = Clamp(volume,0x7fff);
            self.surfaceVoices[side]->parameters[2] = Clamp(rate,0x1fff);
            self.surfaceVoices[side]->parameters[3] = Clamp(PackedPitch(self,self.services->Parameters(),side),0xffff);
            table = self.services->Parameters();
            self.surfaceVoices[side]->parameters[10] = Clamp(table ? int((table[7]>>16)&0x7fff) : 0,0x7fff);
            if (terrain.Key() == 0xd929e923u || terrain.Key() == 0xc1c577d6u)
                if (auto* again = self.surfaceVoices[side]) again->parameters[5] = 1;
            auto* block = self.surfaceVoices[side];
            if (block->handle) self.services->Publish(*block);
        }
        if (void* loop = self.surfaceLoops[side]) {
            table = self.services->Parameters();
            const int blend = table ? int((table[7]>>16)&0x7fff) : 0;
            const int pitch = PackedPitch(self,table,side);
            const int parameters[6]{0,volume,0,pitch,0,blend};
            self.services->UpdateLoop(loop,parameters,self.services->LoopStep());
        }
        if (auto* voice = self.textureVoices[side]) {
            const int share = Product(self.services->TextureShare(),level);
            table = self.services->Parameters();
            const int word = table ? int((table[1]>>16)&0x7fff) : 0;
            voice->parameters[1] = Clamp(Product(word,share),0x7fff);
            self.textureVoices[side]->parameters[2] = Clamp(rate,0x1fff);
            self.textureVoices[side]->parameters[3] = Clamp(PackedPitch(self,self.services->Parameters(),side),0xffff);
            auto* block = self.textureVoices[side];
            if (block->handle) self.services->Publish(*block);
        }
        if (auto* voice = self.transitionVoices[side]) {
            int count = 0;
            if (voice->handle) {
                count = self.services->Claims(*voice);
                if (count > 1 && self.services->Paused()) {
                    self.transitionVoices[side]->parameters[1] = 0;
                    self.transitionVoices[side]->parameters[2] = 0x1000;
                    auto* block = self.transitionVoices[side];
                    if (block->handle) self.services->Publish(*block);
                }
            }
        }
        if (void* stitch = self.transitionStitches[side]) {
            if (!self.services->StitchActive(stitch)) { self.services->DeleteStitch(stitch); self.transitionStitches[side] = nullptr; }
            else {
                table = self.services->Parameters();
                const int blend = table ? int((table[7]>>16)&0x7fff) : 0;
                const int pitch = PackedPitch(self,table,side);
                const int gain = table ? int(table[2]&0x7fff) : 0;
                const int parameters[6]{0,gain,0,pitch,0,blend};
                self.services->UpdateStitch(stitch,parameters);
            }
        }
    }
}
} // namespace nfs::audio
