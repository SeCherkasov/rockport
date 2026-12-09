#if defined(__x86_64__)
#include "game/render/lighting/vehicle_flare_native.h"
#include "game/render/lighting/vehicle_flare_trail.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include <bit>
#include <cstdint>
#include <cstring>
namespace nfs::render {
    namespace {
        template<class Real>struct Renderer {
            using Wide=math::Calculation;
            VehicleFlareEnvironment& env;
            VehicleFlareArguments& args;
            static Wide R(Wide value) {
                return math::RoundCalculation<Real>(value);
            }
            static float F(Wide value) {
                return math::StoreCalculation32(value);
            }
            void Draw(car::CarFlareView& info,const float* position,const float* matrix,int flags,int quiet,int stage) {
                car::CarFlareArguments call{
                    args.view,position,matrix,flags,quiet,stage
                };
                car::CarFlareRenderer::Render(env.car,info,call);
            }
            void Trail(car::CarFlareView& info) {
                VisitVehicleFlareTrail<Real>(info.historySlot, info.historyPositions,
                    info.historyMatrices, env.trailSteps, env.refreshRate,
                    [&] { return static_cast<float*>(env.car.arena.Take(16)); },
                    [&](const float* position, const float* matrix) {
                        Draw(info, position, matrix, 8, 0, 2);
                    });
            }
            void Vehicle(VehicleFlareOwner& vehicle) {
                if (vehicle.hidden||vehicle.state!=3)return;
                auto* const info=vehicle.renderInfo;
                if (!info)return;
                alignas(16)float matrix[16];
                vehicle.FillPose(matrix);
                float position[3];
                std::memcpy(position,matrix+12,12);
                auto* const viewer=env.services.FirstViewer(*args.view);
                if (viewer&&!viewer->Unavailable()) {
                    auto* const seen=viewer->VehicleIdentifier();
                    if (seen&&*seen==vehicle.identifier)return;
                }
                const int quiet=args.quiet,stage=args.stage;
                Draw(*info,position,matrix,0,quiet,stage);
                auto& held=*vehicle.renderInfo;
                if (quiet)return;
                const int mode=args.view->index;
                if (mode==1||mode==2) {
                    if (held.historySlot<0)held.historySlot=0;
                    const int stepped=std::bit_cast<int>(unsigned(held.historySlot)+1u);
                    held.historySlot=stepped;
                    if (stepped>=3)held.historySlot=0;
                    std::memcpy(held.historyMatrices[held.historySlot],matrix,64);
                    float* const destination=held.historyPositions[held.historySlot];
                    destination[1]=F(position[1]);
                    destination[2]=F(position[2]);
                    std::memcpy(destination,position,4);
                }
                const float* const motion=vehicle.motion;
                const float x=motion[0],y=motion[1],z=motion[2];
                const Wide square=R(R(R(Wide(x)*x)+R(Wide(y)*y))+R(Wide(z)*z));
                const Wide speed=R(nfs::SquareRoot(square));
                if (speed>std::bit_cast<float>(0x3e4ccccdu)&&info->trailEnabled)Trail(held);
            }
            void Run() {
                auto* cursor=env.owners.data;
                const int count=env.owners.count;
                if (reinterpret_cast<std::uintptr_t>(cursor)==reinterpret_cast<std::uintptr_t>(cursor)+unsigned(count)*sizeof(*cursor))return;
                for (;;) {
                    Vehicle(**cursor);
                    const auto* begin=env.owners.data;
                    const int remaining=env.owners.count;
                    cursor=reinterpret_cast<VehicleFlareOwner* const*>(reinterpret_cast<std::uintptr_t>(cursor)+sizeof(*cursor));
                    if (reinterpret_cast<std::uintptr_t>(cursor)==reinterpret_cast<std::uintptr_t>(begin)+unsigned(remaining)*sizeof(*cursor))return;
                }
            }
        };
    }
    void VehicleFlareRenderer::Render(VehicleFlareEnvironment& env,VehicleFlareArguments& args) {
        math::WithPrecision([&]<class Real>() {
            Renderer<Real>{
                env,args
            }
            .Run();
        });
    }
}
#endif
