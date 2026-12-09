#pragma once
#include "game/math/calculation.h"
#include <cstddef>
namespace nfs::audio {
// The event is a pointer-free published game packet, unchanged on AMD64.
struct SoundCollisionEvent {
    unsigned unk00[4];
    float normal[3]; unsigned kind;
    float magnitude[3]; unsigned unk2c;
    float pointA[3]; unsigned keyA;
    float pointB[3]; unsigned keyB;
    float velocityA[3]; float speedA;
    float velocityB[3]; float speedB;
};
static_assert(sizeof(SoundCollisionEvent) == 0x70);
static_assert(offsetof(SoundCollisionEvent, speedA) == 0x5c);
// Everything below the event is a borrowed native process view, not a file
// layout. Owners publish geometry/scalars and retain all referenced storage.
struct SoundCollisionBody { float ahead[3], size[3]; math::Calculation topSpeed; };
struct SoundCollisionNode;
struct SoundCollisionRole {
    volatile int kind;
    volatile unsigned collectionKey, vehicleKind;
    SoundCollisionNode* volatile owner;
};
struct SoundCollisionPart {
    const void* registry;
    volatile unsigned collectionKey;
    volatile bool awardsPoints;
    const void* attributeSource;
};
struct SoundCollisionFactors { volatile float first, second; };
struct SoundCollisionNode {
    const void* registry;
    volatile unsigned key;
    SoundCollisionRole* volatile role;
    SoundCollisionBody* volatile body;
    SoundCollisionPart* volatile part;
    const volatile bool* volatile ability;
    SoundCollisionFactors* volatile factors;
};
struct SoundCollisionActor {
    volatile int id;
    volatile bool active, predicate6c, predicate1ac;
};
struct SoundCollisionFlow { volatile int state; };
struct SoundCollisionTalk { volatile bool active; };
struct SoundCollisionRoadblock {
    SoundCollisionPart* const* volatile first;
    SoundCollisionPart* const* volatile last;
};
struct SoundCollisionSpeedTuning {
    const float* volatile values;
    volatile unsigned count;
    const float& fallback;
};
struct SoundCollisionTuning {
    SoundCollisionSpeedTuning speeds;
    volatile float crashThreshold, vehicleThreshold, speedLoss;
};
struct SoundCollisionState {
    SoundCollisionTuning* volatile tuning;
    SoundCollisionSpeedTuning playerSpeeds;
    SoundCollisionTalk* volatile talk;
    SoundCollisionFlow* volatile flow;
    volatile unsigned flags, crashTick, impactTick;
    volatile int pursuitMode, phase, hitCount, points, voiceWordCount;
};
// Response names retain slot identities where the owner action is unknown.
// These dispatch owner/observer actions only; all numerical decisions below
// are computed by the collision implementation, including contact geometry.
enum class SoundCollisionAction { Slot10, Slot14, Slot104, Slot110, Slot114,
    Slot178, Slot17c, Slot180, Slot184, Slot1c8, Slot1cc };
struct SoundCollisionServices {
    virtual SoundCollisionNode* FindNode(unsigned key) = 0;
    virtual SoundCollisionActor* FindKnown(unsigned key) = 0;
    virtual SoundCollisionNode* PlayerNode() = 0;
    virtual SoundCollisionRoadblock* Roadblock() = 0;
    virtual SoundCollisionNode* MatchRoadblock(SoundCollisionRoadblock&, unsigned key) = 0;
    virtual SoundCollisionActor* SelectActive(int mode, bool second) = 0;
    virtual SoundCollisionActor* ClosestCop(bool requireClass, bool acceptFlagged) = 0;
    virtual void Observe(SoundCollisionTalk*, int key, int id, float value) = 0;
    virtual void ActorAction(SoundCollisionActor&, SoundCollisionAction, int level) = 0;
    virtual void NotifyOthers(SoundCollisionActor&) = 0;
    virtual bool BeginFlow(SoundCollisionFlow&) = 0;
    virtual bool ManagerPresent() = 0;
    virtual void ClearPlayback() = 0;
    virtual void ManagerAction() = 0;
    virtual void SetFlowMode(SoundCollisionFlow&, int mode) = 0;
    virtual void StartFlow(SoundCollisionFlow&) = 0;
    virtual void RoadblockImpact(unsigned flags) = 0;
    // Includes the borrowed attribute handle's bind/read/release boundary.
    virtual int SmackablePoints(const void* attributeSource) = 0;
    virtual ~SoundCollisionServices() = default;
};
struct SoundCollisionEnvironment {
    SoundCollisionServices& services;
    const volatile float& magnitudeSquaredThreshold;
    const volatile unsigned& worldClock;
    const volatile unsigned& tractorKind;
    const volatile unsigned& trailerKind;
};
void InitializeSoundAICollisionMagnitudeSquaredThreshold(volatile float& destination);
class SoundAICollisionController {
public:
    static void OnCollision(SoundCollisionState&, SoundCollisionEnvironment&, const SoundCollisionEvent&);
};
} // namespace nfs::audio
