#pragma once
#include "game/car/render/car_flare_native.h"
namespace nfs::render {
    struct VehicleFlareOwner {
        volatile unsigned char hidden;
        volatile int state, identifier;
        car::CarFlareView* volatile renderInfo;
        const float* volatile motion;
        virtual void FillPose(float* matrix)=0;
        virtual ~VehicleFlareOwner()=default;
    };
    struct VehicleFlareRegistry {
        VehicleFlareOwner* const* volatile data;
        volatile int count;
    };
    struct VehicleFlareViewer {
        virtual bool Unavailable()=0;
        virtual const volatile int* VehicleIdentifier()=0;
        virtual ~VehicleFlareViewer()=default;
    };
    struct VehicleFlareServices {
        virtual VehicleFlareViewer* FirstViewer(SceneView&)=0;
        virtual ~VehicleFlareServices()=default;
    };
    struct VehicleFlareEnvironment {
        VehicleFlareRegistry& owners;
        VehicleFlareServices& services;
        car::CarFlareEnvironment& car;
        const volatile int& trailSteps;
        const volatile float& refreshRate;
    };
    struct VehicleFlareArguments {
        SceneView* volatile view;
        volatile int quiet,stage;
    };
    class VehicleFlareRenderer final {
        public:     static void Render(VehicleFlareEnvironment&,VehicleFlareArguments&);
    };
}
