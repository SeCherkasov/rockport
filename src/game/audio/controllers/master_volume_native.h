#pragma once
namespace nfs::audio {
struct MasterVolumeSettings { volatile float levels[7]; };
struct MasterVolumeOwner {
    MasterVolumeSettings* volatile settings;
    volatile unsigned mode, previousMode;
};
struct MasterVolumeServices {
    // The message constructor, hash/resource lookup and queue own dispatch.
    virtual void PostBreaker(MasterVolumeOwner&, bool enabled) = 0;
    virtual ~MasterVolumeServices() = default;
};
struct MasterVolumeEnvironment {
    MasterVolumeOwner* const volatile& owner;
    const volatile unsigned& requestedMask;
    const volatile unsigned* const volatile& movieMode;
    const volatile unsigned& listenerMode;
    const volatile float& frontendVolume;
    MasterVolumeServices& services;
};
struct MasterVolumeSoundController {
    volatile int* volatile output;
    void Update(MasterVolumeEnvironment&);
};
} // namespace nfs::audio
