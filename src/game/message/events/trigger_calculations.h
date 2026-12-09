#pragma once
namespace nfs::message {

struct TriggerChoice { void* target; float weight; };
void* DrawTrigger(const TriggerChoice (&choices)[4], unsigned multiplier, unsigned& seed);
bool SpeedTriggers(const float* velocity, float threshold, bool below);

struct TriggerOrientation {
    float forward[3];
    float side[3];
    bool deriveUp;
};

struct EmergencyBody {
    virtual void Push(float (&vector)[3]) = 0;
    virtual double Speed() = 0;
    virtual void Publish(const float (&vector)[3]) = 0;
};
void PublishEmergencyVector(EmergencyBody&, const float* vector, bool push,
                            const TriggerOrientation* orientation);
struct PursuitSpeedTarget {
    virtual double BodySpeed() = 0;
    virtual void SetSpeed(float speed) = 0;
};
void ApplyPursuitBreakerSpeed(PursuitSpeedTarget&, bool active, const volatile float& factor);

struct AreaStimulusTargets {
    virtual unsigned Count() = 0;
    virtual void* Object(unsigned i) = 0;
    virtual void* Answer(void* object) = 0;
    virtual void Matrix(void* object, float (&matrix)[16]) = 0;
    virtual void Notify(void* answer) = 0;
};
void NotifyAreaTargets(const float* center, float radius, AreaStimulusTargets& targets);
}
