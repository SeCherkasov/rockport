#include "game/audio/vehicle/aems_engine_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::audio {
namespace {
int Add(int a, unsigned b) { return std::bit_cast<int>(unsigned(a)+b); }
int Subtract(int a, unsigned b) { return std::bit_cast<int>(unsigned(a)-b); }
int Product15(int a, int b) { return std::bit_cast<int>(unsigned(a)*unsigned(b)) >> 15; }
int Clamp(int value, int low, int high) { return value < low ? low : value > high ? high : value; }
int High(const unsigned* packed, unsigned index) { return packed == nullptr ? 0 : int((packed[index] >> 16) & 0x7fffu); }
}
// 0x004edd90: the owner range is captured before the callback, the node after
// it, and the blend is rounded only after that node has been captured.
unsigned PublishAemsEngineParameters(AemsEngineRuntime& self) {
    return math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto r = [](Wide value) { return math::RoundCalculation<Real>(value); };
        const float* const range = self.blendRange;
        const Wide reading = self.parameterSource->BlendReading();
        const Wide position = r(r(reading-1000.f)*.00011111111f);
        AemsEngineNode* const held = self.node;
        const float blend = math::StoreCalculation32(r(r(r(Wide(range[1])-range[0])*position)+range[0]));
        if (held == nullptr) return 0u;
        const int base = Add(self.pitchOffset, 16000u);
        const unsigned* const packed = self.readings;
        const int cents = packed == nullptr ? 0 : PitchMultiplier(packed[2]&0xffffu, self.pitchTables);
        const Wide scaled = math::IntegerFloatProduct<Real>(cents, .00024414062f);
        self.pitchScale = math::StoreCalculation32(scaled);
        const int pitch = math::IntegerConversion::ToInt32(r(math::IntegerCalculationProduct<Real>(base, scaled)-16000.f));
        const int scale = High(packed, 0);
        self.output[1] = scale;
        const int sourceLevel = self.parameterSource->sourceLevel;
        AemsEngineNode* const first = self.node;
        const int shaped = Subtract(Product15(Product15(sourceLevel, scale), 0x7fff), 0x7fffu);
        first->parameters[4] = Clamp(shaped, -0x7fff, 0);
        self.node->parameters[5] = Clamp(shaped, -0x7fff, 0);
        self.node->parameters[1] = Clamp(math::IntegerConversion::ToInt32(blend), 0, 10000);
        self.node->parameters[16] = Clamp(pitch, -0x3fff, 0x3fff);
        const Wide levelReading = self.parameterSource->LevelReading();
        const int level = math::IntegerConversion::ToInt32(r(levelReading*10.24f));
        self.node->parameters[3] = Clamp(level, 0, 0x400);
        self.node->parameters[17] = Clamp(self.parameterSource->obstruction, 0, 0x400);
        int gate = 0;
        if (self.readings != nullptr) {
            const bool enabled = self.services->VolumeEnabled();
            const unsigned word = self.readings[0];
            if (enabled) gate = int(word & 0xffffu);
        }
        self.node->parameters[15] = Clamp(gate, 0, 0x10000);
        int air = High(self.readings, 2);
        const int ceiling = self.parameterSource->airCeiling;
        if (ceiling < air) air = ceiling;
        const int finalAir = Clamp(air, 0, 0x61a8);
        self.node->parameters[21] = finalAir;
        AemsEngineNode* const node = self.node;
        return node->inner == nullptr ? unsigned(finalAir) : unsigned(self.services->Publish(*node));
    });
}
}
