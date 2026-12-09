#pragma once
#include <span>
namespace nfs::camera {
struct FramePublicationEnvironment;
}
namespace nfs::render {
// Native owners publish borrowed views of every live frontend car record.
struct AimedCarTarget {
    const volatile int& index;
    const volatile int& state;
    const float* position;
    const float* facing;
    const float* up;
};
struct AimedDebugTargets {
    virtual int Count() = 0;
    // The stripped retail picker yields null. Its original null-read boundary
    // belongs to this runtime provider; no substitute target is supplied here.
    virtual const float* Probe(int index) = 0;
    virtual ~AimedDebugTargets() = default;
};
struct AimedSceneEnvironment {
    const volatile int& flow;
    const volatile unsigned& farPlaneWord;
    std::span<const AimedCarTarget> cars;
    AimedDebugTargets& debug;
    camera::FramePublicationEnvironment& publication;
};
// The original no-match path consumes unwritten stack bytes. Its incoming
// storage remains explicit rather than being replaced with an invented target.
struct AimedTargetScratch {
    float aimed[3];
    float faced[3];
};
} // namespace nfs::render
