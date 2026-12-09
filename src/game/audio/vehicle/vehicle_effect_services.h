#pragma once
namespace nfs::audio {
enum class VehicleEffectKind { Helicopter, SparkChatter, Truck };
struct VehicleEffectVoice {
    void* inner;
    // SparkChatter's owner reference is a native pointer, not a scalar word.
    void* owner;
    int parameters[12];
};
class VehicleEffectServices {
public:
    virtual bool VolumeEnabled() = 0;
    virtual int AttributeWeight() = 0;
    virtual VehicleEffectVoice* Allocate(VehicleEffectKind) = 0;
    virtual int Submit(VehicleEffectKind, VehicleEffectVoice&) = 0;
    virtual void Request(VehicleEffectKind) = 0;
    virtual unsigned ReadClaims(VehicleEffectVoice&) = 0;
    virtual void Publish(VehicleEffectKind, VehicleEffectVoice&) = 0;
    virtual void Release(VehicleEffectVoice*) = 0;
    virtual ~VehicleEffectServices() = default;
};
}
