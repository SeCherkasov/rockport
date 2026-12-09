#pragma once
#include "game/audio/vehicle/pitch_curve.h"
namespace nfs::audio {
struct AemsEngineNode {
    void* inner;
    // The scalar block originally starts at node+4 and ends at node+68.
    int parameters[26];
};
struct AemsEngineParameterSource {
    int sourceLevel;
    int obstruction;
    int airCeiling;
    virtual math::Calculation BlendReading() = 0;
    virtual math::Calculation LevelReading() = 0;
    virtual ~AemsEngineParameterSource() = default;
};
class AemsEngineServices {
public:
    virtual bool VolumeEnabled() = 0;
    virtual int Publish(AemsEngineNode&) = 0;
    virtual ~AemsEngineServices() = default;
};
struct AemsEngineRuntime {
    int* output;
    const unsigned* readings;
    AemsEngineNode* node;
    AemsEngineParameterSource* parameterSource;
    const float* blendRange;
    float pitchScale;
    int pitchOffset;
    PitchCurveTables pitchTables;
    AemsEngineServices* services;
};
unsigned PublishAemsEngineParameters(AemsEngineRuntime&);
}
