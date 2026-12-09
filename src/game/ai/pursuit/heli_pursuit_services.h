#pragma once

namespace nfs::ai {
namespace heli {
struct RegistryOwner {
    void* unknown00;
    void* volatile registry;
};
struct DriverHolder {
    unsigned char unknown00[0x1c];
    void* volatile owner;
};
struct AttributeInstance {
    unsigned char unknown00[8];
    const void* volatile collection;
};
struct Speech {
    unsigned char unknown00[0xe0];
    void* volatile voice;
};
} // namespace heli
// Required borrowed game services. Their owner retains all interface,
// collision-listener, audio and registry lifetimes across an action step.
struct HeliPursuitServices {
    void* context;
    void* (*session)(void*);
    void* (*resolveCollisionParty)(void*, unsigned key);
    void* (*pullAttributes)(void*, void* registry);
    heli::Speech* const volatile* speech;
    volatile unsigned char* skidDisabled;
    volatile unsigned char* skidActive;
};
} // namespace nfs::ai
