#if defined(__x86_64__)
#include "game/car/render/car_flare_native.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"
#include <bit>
#include <algorithm>
#include <cstring>
#include <type_traits>
#include <cstdint>
namespace nfs::car {
    void* FlareFrameArena::Take(unsigned bytes) {
        unsigned char*const block=cursor;
        const auto after=reinterpret_cast<std::uintptr_t>(block)+bytes;
        if (after>=reinterpret_cast<std::uintptr_t>(limit)) {
            overflowFlag=1;
            overflowBytes=overflowBytes+bytes;
            return nullptr;
        }
        cursor=reinterpret_cast<unsigned char*>(after);
        return block;
    }
    namespace {
        template<class Real>struct Scalar {
            math::Calculation value;
            template<class T>requires std::is_arithmetic_v<T> Scalar(T v):value(v) {
            }
            operator math::Calculation()const{
                return value;
            }
            static Scalar R(math::Calculation v) {
                return math::RoundCalculation<Real>(v);
            }
            friend Scalar operator+(Scalar a,Scalar b) {
                return R(a.value+b.value);
            }
            friend Scalar operator-(Scalar a,Scalar b) {
                return R(a.value-b.value);
            }
            friend Scalar operator*(Scalar a,Scalar b) {
                return R(a.value*b.value);
            }
            friend Scalar operator/(Scalar a,Scalar b) {
                return R(a.value/b.value);
            }
#define BINARY(op) template<class T>requires std::is_arithmetic_v<T>friend Scalar operator op(Scalar a,T b) {return a op Scalar(b);} template<class T>requires std::is_arithmetic_v<T>friend Scalar operator op(T a,Scalar b) {return Scalar(a) op b;}
            BINARY(+) BINARY(-) BINARY(*) BINARY(/)
#undef BINARY
        };
        struct LampState {
            float*block;
            const float*projectedCentre;
            int kindTwo,whiteOn,index;
            volatile float time,left,right,brakeLeft,glow,brakeRight,reverse,reverseToo,copRed,copBlue,copWhite,flicker;
        };
        template<class Real>bool ResolveLamp(PoliceFlareTuning&,LampState&,unsigned,volatile float&,bool&);
        template<class Real>class Renderer {
             using Number=Scalar<Real>;
            static Number Wide(float v) {
                return v;
            }
            static float Store(Number v) {
                return math::StoreCalculation32(v.value);
            }
            CarFlareEnvironment&env;
            PoliceFlareTuning&police;
            static int Next(int value,int period) {
                return std::bit_cast<int>(unsigned(value)+1u)%period;
            }
            public:
            explicit Renderer(CarFlareEnvironment&env):env(env),police(env.police) {
            }
            void Render(CarFlareView&info,CarFlareArguments&args) {
                LampState s;
                s.time=Store(Wide(env.elapsedSeconds)+info.blinkOffset);
                s.block=static_cast<float*>(env.arena.Take(64));
                if (!s.block)return;
                std::memcpy(s.block,args.pose,64);
                const float*const place=args.place;
                s.projectedCentre=place;
                std::memcpy(s.block+12,place,12);
                s.block[15]=1;
                if (args.headlights)CarHeadlightProjection::Render(env.headlights,s.block);
                if (info.ownerKind&&*info.ownerKind==1&&(info.on&0x1000u))args.view->unknown54=args.view->unknown54+1u;
                int pixels=args.view->ProjectedSphereSize(s.projectedCentre,info.radius);
                if (env.cameraMode==3)pixels=math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(pixels,env.modePixelScale));
                if (pixels<std::bit_cast<int>(unsigned(args.view->minimumPixelSize))||args.view->ClassifyBounds(info.minimum,info.maximum,s.block)==0)return;
                const int slot=*info.kindSlot;
                int kind;
                std::memcpy(&kind,info.kindTable+std::ptrdiff_t(slot)*0xd0+0x94,4);
                s.kindTwo=kind==2;
                s.left=env.cinematic?0:1;
                s.right=s.left;
                s.brakeLeft=0.5f;
                s.brakeRight=0.5f;
                s.glow=0;
                s.reverse=0;
                s.reverseToo=0;
                s.copRed=0;
                s.copBlue=0;
                s.copWhite=0;
                s.whiteOn=0;
                unsigned wanted=unsigned(args.flags);
                for (unsigned i=0;i<3;++i)if (env.forcedFlags[i])wanted|=1u<<i;
                if (wanted&1) {
                    s.left=Store(Wide(s.left)+1);
                    s.right=Store(Wide(s.right)+1);
                } else if (wanted&8) {
                    s.left=0;
                    s.right=0;
                }
                if (wanted&2) {
                    s.brakeLeft=1.5f;
                    s.brakeRight=1.5f;
                    s.glow=1;
                }
                const unsigned on=info.on,broken=info.broken;
                if (on&1)s.left=1;
                if (broken&1)s.left=0;
                if (on&2)s.right=1;
                if (broken&2)s.right=0;
                if (on&0x40) {s.reverse=1; s.reverseToo=1;}
                if (broken&0x40) {s.reverse=0; s.reverseToo=0;}
                if (on&8)s.brakeLeft=Store(Wide(s.brakeLeft)+16.0f);
                if (broken&8)s.brakeLeft=0;
                if (on&0x10)s.brakeRight=Store(Wide(s.brakeRight)+16.0f);
                if (broken&0x10)s.brakeRight=0;
                if (on&0x20)s.glow=16.5f;
                if (broken&0x20)s.glow=0;
                if (on&0x40)s.reverse=Store(Wide(s.reverse)+16.0f);
                if (broken&0x40)s.reverse=0;
                if (on&0x80)s.reverseToo=Store(Wide(s.reverseToo)+16.0f);
                if (broken&0x80)s.reverseToo=0;
                if (on&0x1000)s.copRed=police.levels[0];
                if (on&0x2000)s.copBlue=police.levels[1];
                if (on&0x4000) {
                    s.copWhite=police.levels[2];
                    s.whiteOn=1;
                }
                if (broken&0x1000)s.copRed=0;
                if (broken&0x2000)s.copBlue=0;
                if (broken&0x4000)s.copWhite=0;
                const int next=Next(police.flickerCounter,police.period);
                const float flickerArg=Store((Number(0)*police.scale+s.time)*police.multiplier+std::bit_cast<float>(0x3fc90fdbu));
                police.flickerCounter=next;
                s.flicker=math::StoreCalculation32(math::SineOfRadians(flickerArg));
                s.index=0;
                for (auto*link=info.head.next;link!=&info.head;link=link->next) {
                    auto&record=link->record;
                    float scale=1;
                    if (s.kindTwo&&record.type==1)record.type=2;
                    if ((args.filter&2)&&record.type!=1)continue;
                    const int lit=args.filter&1;
                    if (lit) {
                        if (record.type<5||record.type>12)continue;
                        scale=10;
                    }
                    volatile float level;
                    bool full=false;
                    if (!ResolveLamp<Real>(police,s,link->name,level,full)) {
                        ++s.index;
                        continue;
                    }
                    if (!full) {
                        if (!(level>0)) {
                            ++s.index;
                            continue;
                        }
                        if (level>1)level=1;
                    }
                    const int headlights=args.headlights;
                    render::FlareArguments flare{
                        args.view,&record,s.block,level,headlights?1:0,headlights?2:lit?1:0,headlights?info.reflectionHeight:0,0,headlights?1:scale
                    };
                    render::RenderFlare(env.flare,flare);
                    ++s.index;
                }
                if (args.view->index!=1||args.headlights)return;
                const float*const point=args.place;
                float moved[3];
                for (unsigned i=0;i<3;++i)moved[i]=Store(Wide(env.lightPositionOffset[i])+point[i]);
                const bool override=env.overrideLight!=0;
                const float*const output=override?moved:point;
                const float size=override?float(env.lightSize):1;
                const unsigned index=env.lightIndex;
                if (s.copRed>0)env.services.DynamicLight(index,std::bit_cast<float>(0x3f4ccccdu),std::bit_cast<float>(0x3e4ccccdu),0,Store(Wide(size)*s.copRed),output);
                else if (s.copBlue>0)env.services.DynamicLight(index,std::bit_cast<float>(0x3e4ccccdu),std::bit_cast<float>(0x3e4ccccdu),std::bit_cast<float>(0x3f4ccccdu),Store(Wide(size)*s.copBlue),output);
                else env.services.RestoreLight(index);
            }
        };
        template<class Real>bool ResolveLamp(PoliceFlareTuning& police,LampState& state, unsigned hash, volatile float& level, bool& full) {
           using Number=Scalar<Real>;
            const auto Wide=[](float v){return Number(v);};
            const auto Next=[](int value,int period){return std::bit_cast<int>(unsigned(value)+1u)%period;};
            volatile float& time = state.time;
            volatile float& left = state.left;
            volatile float& right = state.right;
            volatile float& brakeLeft = state.brakeLeft;
            volatile float& glow = state.glow;
            volatile float& brakeRight = state.brakeRight;
            volatile float& reverse = state.reverse;
            volatile float& reverseToo = state.reverseToo;
            volatile float& copRed = state.copRed;
            volatile float& copBlue = state.copBlue;
            volatile float& copWhite = state.copWhite;
            volatile float& flicker = state.flicker;
            int& whiteOn = state.whiteOn;
            int& index = state.index;
            switch (hash) {
                case 0x31a66786u:         level = brakeLeft;
                break;
                case 0xbf700a79u:         level = brakeRight;
                break;
                case 0x7a5b2f25u:         level = reverse;
                break;
                case 0x7adf7ef8u:         level = reverseToo;
                break;
                case 0xa2a2fc7cu:         level = glow;
                break;
                case 0x28cd78f5u:         // 0x007431DD: full, past both range tests.
                level = 1.0f;
                full = true;
                break;
                case 0x9db90133u:         // 0x007430AF..0x007430CC
                if (whiteOn != 0) {
                    level = Wide(flicker) * left;
                } else {
                    level = left;
                }
                break;
                case 0xd09091c6u:         // 0x00743197..0x007431B3
                if (whiteOn != 0) {
                    level = (Wide(1.0f) - flicker) * right;
                } else {
                    level = right;
                }
                break;
                case 0x1e4150b4u:     case 0x41489594u:     case 0x6a52a241u:     case 0xe662c161u: {
                    // 0x00742DD8, 0x00742E81, 0x00742F3A, 0x007430F4: two sines,
                    // one on the period at 0x009B3504, one on 0x009B0BD0 with a
                    // phase; the counter at 0x009B3718 advances modulo 0x0090353C.
                    // The red pair takes the phase at 0x009B0974, the blue pair
                    // the one at 0x009B27E0; 0x1E4150B4 and 0xE662C161 keep the
                    // product in their colour's level.
                    const int next =             Next(police.lampCounter, police.period);
                    const bool red = hash == 0x1e4150b4u || hash == 0x41489594u;
                    const float phase = red ? police.redPhase                                 : police.bluePhase;
                    const float first =             Wide(std::bit_cast<float>(0x40c90fdbu)) / police.swingPeriod *                 time +             std::bit_cast<float>(0x3fc90fdbu);
                    police.lampCounter = next;
                    volatile float swing =             math::SineOfRadians(first);
                    const float second =             Wide(std::bit_cast<float>(0x40c90fdbu)) / police.phasePeriod *                 time +             phase + std::bit_cast<float>(0x3fc90fdbu);
                    const math::Calculation gate =             math::SineOfRadians(second);
                    volatile float& colour = red ? copRed : copBlue;
                    const bool keep = hash == 0x1e4150b4u || hash == 0xe662c161u;
                    if (gate > std::bit_cast<float>(0x3e4ccccdu)) {
                        if (keep) {
                            colour = Wide(swing) * swing * colour;
                            level = colour;
                        } else {
                            level = Wide(swing) * swing * colour;
                        }
                    } else {
                        if (keep) {
                            colour = Wide(0.0f) * colour;
                            level = colour;
                        } else {
                            level = Wide(0.0f) * colour;
                        }
                    }
                    break;
                }
                case 0xb4348dbau: {
                    // 0x0074300F..0x0074309D: the white strobe, three sines.
                    const int next =             Next(police.lampCounter, police.period);
                    const float first =             Wide(std::bit_cast<float>(0x40c90fdbu)) / police.swingPeriod *                 time +             std::bit_cast<float>(0x3fc90fdbu);
                    police.lampCounter = next;
                    volatile float swing =             math::SineOfRadians(first);
                    const int nextFlicker =             Next(police.flickerCounter, police.period);
                    const float second =             (Number(math::IntegerFloatProduct<Real>(index, police.scale)) +              time) *                 police.multiplier +             std::bit_cast<float>(0x3fc90fdbu);
                    police.flickerCounter = nextFlicker;
                    const math::Calculation wave =             math::SineOfRadians(second);
                    const float third = Number(wave) * (Wide(swing) * swing) * copWhite *                             police.whiteAmplitude;
                    level = math::SineOfRadians(third);
                    break;
                }
                default:         // 0x0074323D: counted, not drawn.
                return false;
            }
            return true;
        }
    }
    bool ResolvePoliceFlare(PoliceFlareTuning& tuning,unsigned name,float seconds,int index,
                           float& red,float& blue,float& white,float& level) {
        switch(name){
        case 0x1e4150b4u:case 0x41489594u:case 0x6a52a241u:
        case 0xe662c161u:case 0xb4348dbau:case 0x28cd78f5u:break;
        default:return false;
        }
        LampState state{};state.time=seconds;state.index=index;
        state.copRed=red;state.copBlue=blue;state.copWhite=white;
        volatile float resolved=0;bool full=false;
        const bool found=math::WithPrecision([&]<class Real>(){
            return ResolveLamp<Real>(tuning,state,name,resolved,full);
        });
        red=state.copRed;blue=state.copBlue;white=state.copWhite;
        level=full?resolved:resolved>0?std::min(float(resolved),1.f):0.f;
        return found;
    }
    void CarFlareRenderer::Render(CarFlareEnvironment&env,CarFlareView&info,CarFlareArguments&args) {
        math::WithPrecision([&]<class Real>() {
            Renderer<Real>(env).Render(info,args);
        });
    }
}
#endif
