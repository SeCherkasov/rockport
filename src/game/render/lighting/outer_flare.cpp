#if defined(__x86_64__)
#include "game/render/lighting/outer_flare.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstring>
namespace nfs::render {
    void PlotSunAnchorMarks(PooledFlareState& pool,const float first[3],const float second[3],const float eye[3]) {
        PooledFlareRenderer::InitializeRecords(pool);
        math::WithPrecision([&]<class Real>() {
            const auto round=[](math::Calculation x){return math::RoundCalculation<Real>(x);};
            const auto store=[](math::Calculation x){return math::StoreCalculation32(x);};
            const auto square=[&](float x){return round(math::Calculation(x)*x);};
            const auto sum=round(round(square(first[2])+square(first[1]))+square(first[0]));
            const auto inverseWide=round(1/round(std::sqrt(sum)));
            const float inverse=store(inverseWide);
            for(unsigned index=0;index<2;++index){
                const float* vector=index?second:first;const float distance=index?60.f:40.f;
                const auto x=store(round((index?math::Calculation(inverse):inverseWide)*vector[0]));
                const auto y=round(math::Calculation(inverse)*vector[1]);
                const auto z=round(math::Calculation(inverse)*vector[2]);
                const float scaledX=store(round(math::Calculation(x)*distance));
                const float scaledY=store(round(y*distance));
                const auto scaledZ=round(z*distance);
                if(auto* record=PooledFlareRenderer::TakeSlot(pool,index?0xfc00f6u:0xfeu)){
                    record->position[0]=store(round(math::Calculation(scaledX)+eye[0]));
                    record->position[1]=store(round(math::Calculation(scaledY)+eye[1]));
                    record->position[2]=store(round(scaledZ+eye[2]));
                    record->flags=2;record->type=0x15;
                }
            }
        });
    }
    void WorldFlareRenderer::Render(WorldFlareEnvironment& env,WorldFlareArguments& args) {
        if (!env.enabled||env.flowState!=6)return;
        SceneView* const view=args.view;
        const auto*position=reinterpret_cast<const float*>(static_cast<const char*>(view->camera)+64);
        WorldFlareRegion*const region=env.source.FindRegion(position);
        if (!region||region->count<=0)return;
        const int kind=args.kind;
        int index=0;
        do {
            const int identifier=region->identifiers[index];
            WorldFlareGroup*const group=env.source.Section(unsigned(identifier));
            if (group&&view->ClassifyBounds(group->minimum,group->maximum,nullptr)!=0) {
                FlareLink*link=group->head.next;
                while (link!=&group->head) {
                    FlareArguments flare{
                        view,&link->record,env.defaultWorld,1,0,kind,0,0,1
                    };
                    RenderFlare(env.flare,flare);
                    link=link->next;
                }
            }
            ++index;
        }while (index<region->count);
    }
    void PooledFlareRenderer::InitializeRecords(PooledFlareState&pool) {
        if (pool.initialized)return;
        pool.initialized=true;
        for (auto&record:pool.records) {
            record.flags=0;
            record.axis[0]=record.axis[1]=0;
            record.axis[2]=-1;
            record.reflectionHeight=999;
        }
    }
    FlareRecord*PooledFlareRenderer::TakeSlot(PooledFlareState&pool,unsigned mask) {
        const unsigned taken=pool.control.count;
        if (taken==PooledFlareState::Capacity)return nullptr;
        pool.viewMasks[taken]=mask;
        pool.control.count=taken+1;
        return pool.records+taken;
    }
    void PooledFlareRenderer::Render(PooledFlareEnvironment&env,SceneView&view) {
        const unsigned mask=1u<<(unsigned(view.index)&31u);
        const volatile PooledFlareControl&control=env.pool.control;
        if (std::bit_cast<int>(control.count)<=0)return;
        unsigned index=0;
        do {
            FlareRecord&record=env.pool.records[index];
            const unsigned char kind=static_cast<unsigned char>(record.type);
            bool pass=true;
            if (kind==0x12&&control.gates[0]==0)pass=false;
            if (pass) {
                unsigned bits;
                std::memcpy(&bits,record.position,4);
                const int turn=math::IntegerConversion::ToInt32FromFloatBits(bits);
                int gate=turn%3;
                if (gate<0)gate=-gate;
                if (kind==0x11&&control.gates[gate]==0)pass=false;
                if (kind==0x13&&control.gates[2]==0)pass=false;
            }
            if (pass) {
                float amount=1;
                if (kind==0x15) {
                    const float*const source=env.source.Opacity();
                    if (source)amount=math::WithPrecision([&]<class Real>() {
                        return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(1)-*source));
                    });
                    if (env.source.Hidden(1))amount=0;
                    amount=math::StoreCalculation32(amount);
                }
                if (!(static_cast<const volatile unsigned&>(env.pool.viewMasks[index])&mask)) {
                    const int mode=view.index;
                    const bool ordinary=mode==3||(mode>=0x12&&mode<=0x17);
                    const int reflection=mode==4?2:0;
                    const int drawKind=ordinary?1:mode==4?2:mode==1?3:4;
                    const float intensity=ordinary||mode==4?amount:1;
                    FlareArguments flare{
                        &view,&record,env.defaultWorld,intensity,reflection,drawKind,0,0,1
                    };
                    RenderFlare(env.flare,flare);
                }
            }
            ++index;
        }while (std::bit_cast<int>(index)<std::bit_cast<int>(control.count));
    }
}
#endif
