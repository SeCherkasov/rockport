#pragma once

#include <array>
#include <cstdint>

namespace nfs::render::xbox360_environment {
// File schema and source field identities; authored values remain external.
struct PresetField { unsigned key, count, valueIndex; };
template<unsigned Count> struct PresetRecord {
    unsigned key;
    std::array<float,Count> values;
    unsigned fieldMask;
};
struct AmbientScale { unsigned solidKey, word; };
inline constexpr PresetField kVisualLookFields[] = {
    {0xaaaccdf3u, 16, 0}, // BlackBloomCurve
    {0x7e609e04u, 1, 16}, // BlackBloomIntensity
    {0x1d521c97u, 16, 17}, // ColourBloomCurve
    {0x0913f193u, 1, 33}, // ColourBloomIntensity
    {0x06d0cd52u, 4, 34}, // ColourBloomTint
    {0x771bbe7fu, 1, 38}, // Desaturation
    {0x51376819u, 16, 39}, // DetailMapCurve
    {0x107c0f71u, 1, 55}, // DetailMapIntensity
};
inline constexpr PresetField kTimeOfDayFields[] = {
    {0x52194d72u, 4, 0}, // AmbientColour
    {0xb656e7c6u, 1, 4}, // CarSpecScale
    {0x7623feb2u, 4, 5}, // DiffuseColour
    {0x747f53a9u, 1, 9}, // EnvSkyBrightness
    {0xbbe84a95u, 4, 10}, // FixedFunctionSkyColor
    {0x72606030u, 1, 14}, // FogDistanceScale
    {0xc91c60c7u, 4, 15}, // FogHazeColour
    {0x02c1f6cau, 1, 19}, // FogHazeColourScale
    {0x9095e8b8u, 1, 20}, // FogSkyColourScale
    {0x5855b1e7u, 4, 21}, // SpecularColour
    {0x00756239u, 1, 25}, // FogInLightScatter
    {0x1d76ea96u, 4, 26}, // FogSkyColour
    {0x2ef8a8bfu, 1, 30}, // FogSunFalloff
};
inline constexpr PresetField kVisualEffectFields[] = {
    {0x4ef07d5du, 1, 0}, // _testvalue
    {0x523266f4u, 16, 1}, // graph
    {0x1c65e7d4u, 1, 17}, // heattrigger
    {0xf6b8b5edu, 1, 18}, // length
    {0xceb0a9b0u, 1, 19}, // magnitude
    {0xd0b003f4u, 1, 20}, // radialblur_scale
    {0x8bc39288u, 1, 21}, // radialblur_uvoffset
};
// XEP4 extends XEP3 with the ordered external Part1 flare/particle commands.
// Numeric commands retain both float and exact integer representations: the
// loaded database's declared type selects the representation, never spelling.
enum class AttributeOperationKind : unsigned {
    Number = 0, IntegerNumber = 1, ReferenceClass = 2,
    ReferenceCollection = 3, Resize = 4,
};
struct AttributeOperation {
    unsigned classKey, recordKey, fieldKey, element, component;
    AttributeOperationKind kind;
    unsigned floatWord, integerWord;
};
static_assert(sizeof(AttributeOperation)==32);
inline constexpr unsigned kPart1OperationCount = 202;
inline constexpr unsigned kEnvironmentPackBytes = 4596 + 4 + 32*kPart1OperationCount + 12;
}  // namespace nfs::render::xbox360_environment
