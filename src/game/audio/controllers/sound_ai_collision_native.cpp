#if defined(__x86_64__)
#include "game/audio/controllers/sound_ai_collision_native.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/random.h"
#include "game/math/legacy/lengthof.h"
#include <bit>
#include <cmath>
namespace nfs::audio {
namespace {
using math::Calculation;
template<class Real> struct Collision {
    SoundCollisionState& s;
    SoundCollisionEnvironment& env;
    const SoundCollisionEvent& e;
    struct Parties { int found=0, able=0; SoundCollisionActor* mineA=nullptr; SoundCollisionActor* mineB=nullptr; SoundCollisionNode* a=nullptr; SoundCollisionNode* b=nullptr; };
    static Calculation R(Calculation x) { return math::RoundCalculation<Real>(x); }
    static float F(Calculation x) { return math::StoreCalculation32(x); }
    static bool Same(const SoundCollisionNode* a, const SoundCollisionNode* b) { return !a||!b ? a==b : a->registry==b->registry; }
    static float Entry(SoundCollisionSpeedTuning& t, unsigned i) { return t.count>i ? t.values[i] : t.fallback; }
    Calculation Length(const float* value) { return math::LengthOf_410180(value); }
    float Share(bool player=false) {
        const float speed=F(R(Calculation(e.speedA)+e.speedB));
        const float low=F(R(Calculation(Entry(player?s.playerSpeeds:s.tuning->speeds,0))*0.44703f));
        const auto high=R(Calculation(Entry(player?s.playerSpeeds:s.tuning->speeds,1))*0.44703f);
        const auto ratio=R(R(Calculation(speed)-low)/R(high-low));
        const float rounded=F(ratio);
        if(player) return math::Clamp_401d70(rounded,0,1);
        if(!(ratio<1))return 1;
        return 0>rounded?0:rounded;
    }
    void Observe(int key,int id,float value) { env.services.Observe(s.talk,key,id,value); }
    void Act(SoundCollisionActor* actor,SoundCollisionAction action,int level=0) { env.services.ActorAction(*actor,action,level); }
    Parties Resolve() {
        Parties p;
        if(e.keyA)p.a=env.services.FindNode(e.keyA);
        if(e.keyB)p.b=env.services.FindNode(e.keyB);
        if(p.a){p.mineA=env.services.FindKnown(e.keyA);if(p.mineA)p.found=1;if(p.a->ability&&*p.a->ability)p.able=1;}
        if(p.b){p.mineB=env.services.FindKnown(e.keyB);if(p.mineB)++p.found;if(p.b->ability&&*p.b->ability)++p.able;}
        return p;
    }
    void Crash(const Parties& p) {
        const float level=Share();
        auto* face=p.a->role;
        if(!face)return;
        const int what=face->kind;
        if(what==2){
            auto* mine=p.mineA?p.mineA:p.mineB;
            if(!mine||static_cast<short>(p.able)<=0||!mine->active)return;
            if(level>=s.tuning->crashThreshold){
                auto* talk=s.talk;
                Act(mine,talk&&talk->active?SoundCollisionAction::Slot114:SoundCollisionAction::Slot104);
            }
            if(mine->predicate1ac&&static_cast<unsigned>(s.voiceWordCount)>1)env.services.NotifyOthers(*mine);
            Observe(4,mine->id,level);return;
        }
        if(what!=0)return;
        const float closing=F(Length(e.velocityA));
        const auto top=p.a->body->topSpeed;
        const auto ratio=closing>0?R(top/closing):1;
        if(!(ratio<R(1.0-s.tuning->speedLoss)))return;
        s.crashTick=env.worldClock;
        if(s.phase!=0||s.pursuitMode!=2)return;
        auto* cop=env.services.SelectActive(0,true);
        if(cop)Observe(5,cop->id,level);
    }
    bool ActiveFactors(SoundCollisionNode& node) {
        if(!node.factors)return false;
        const float f=node.factors->first;
        const float first=math::Clamp_401d70(f,0,1);
        const float v=node.factors->second;
        const float second=math::Clamp_401d70(v,0,1);
        return first>0||second>0;
    }
    void Restart(SoundCollisionActor* mine) {
        if(s.pursuitMode!=1||(s.flags&0x200))return;
        auto* flow=s.flow;
        const int state=flow->state;
        if(state==4||state==1||state==5||!env.services.BeginFlow(*flow))return;
        if(!env.services.ManagerPresent())return;
        env.services.ClearPlayback();env.services.ManagerAction();s.impactTick=env.worldClock;
        Act(mine,SoundCollisionAction::Slot1cc);
        auto* again=s.flow;again->state=again->state==4?5:1;
        env.services.SetFlowMode(*s.flow,2);env.services.StartFlow(*s.flow);s.flags=s.flags|0x200;
    }
    bool Roadblock(SoundCollisionNode& other,float share) {
        auto* road=env.services.Roadblock();auto* match=road?env.services.MatchRoadblock(*road,other.key):nullptr;
        if(match){if(Same(match,&other))env.services.RoadblockImpact(0x40);return true;}
        Observe(3,-1,share);return false;
    }
    bool Smacked(SoundCollisionNode& other) {
        auto* role=other.role;if(!role)return false;
        const unsigned c=role->collectionKey;return c==0x38b38226||c==0x54b10e38||c==0x2e149eac;
    }
    static Calculation Dot(const float* a,const float* b) { return R(R(R(Calculation(a[0])*b[0])+R(Calculation(a[2])*b[2]))+R(Calculation(a[1])*b[1])); }
    int Classify(const Parties& p,SoundCollisionNode& me,SoundCollisionNode& other) {
        auto* meCar=me.body;auto* otherCar=other.body;
        const float* pointMine=p.mineA?e.pointA:e.pointB;
        const float* pointOther=p.mineA?e.pointB:e.pointA;
        // Owner geometry is sampled before classification, as in the original
        // VectorFn publications; response callbacks cannot change this frame.
        float otherAhead[3],otherSize[3],meAhead[3],meSize[3];
        for(unsigned i=0;i<3;++i){otherAhead[i]=otherCar->ahead[i];otherSize[i]=otherCar->size[i];}
        const float* otherMove=other.key==e.keyA?e.velocityA:e.velocityB;
        for(unsigned i=0;i<3;++i){meAhead[i]=meCar->ahead[i];meSize[i]=meCar->size[i];}
        const float* meMove=me.key==e.keyA?e.velocityA:e.velocityB;
        const auto heading=Dot(otherAhead,meAhead);
        const float otherAlong=F(std::fabs(Dot(e.normal,otherMove)));
        const float meAlong=F(std::fabs(Dot(meMove,e.normal)));
        if(heading>=0.7f){
            if(R(Calculation(otherSize[0])*0.75f)<std::fabs(Calculation(pointMine[0]))&&R(Calculation(meSize[0])*0.75f)<std::fabs(Calculation(pointOther[0])))return otherAlong>meAlong?0:7;
            if(!(R(Calculation(meSize[2])*0.75f)<=pointOther[2]))return 0;
            if(!(R(Calculation(otherSize[2])*-0.75f)>=pointMine[2]))return 0;
            const float meLength=F(Length(meMove));return Length(otherMove)<meLength?1:0;
        }
        if(heading>-0.7f&&heading<0.7f){
            const bool go=R(Calculation(meSize[2])*0.7f)<=pointOther[2];
            const int how=R(Calculation(otherSize[2])*0.7f)<=pointMine[2]?2:3;return go?how:0;
        }
        return heading<=-0.7f&&meAlong>otherAlong?5:0;
    }
    bool MayReport(SoundCollisionActor* mine,bool rammed,bool smacked,bool lively) {
        s.impactTick=env.worldClock;
        if(!mine||rammed||smacked||lively||(s.flags&0x400))return false;
        Act(mine,SoundCollisionAction::Slot1cc);
        if(s.pursuitMode==1||s.pursuitMode==999||mine->predicate6c||!mine->active)return false;
        return true;
    }
    void Publish(SoundCollisionActor* mine,int how,float share) {
        const auto action=how==1?SoundCollisionAction::Slot178:how==3?SoundCollisionAction::Slot184:how==5?SoundCollisionAction::Slot17c:SoundCollisionAction::Slot180;
        if(share>0.15f&&share<=0.5f){if(how==1||how==3||how==5||how==7)Act(mine,action,1);return;}
        if(share>0.5f&&share<=0.75f){
            const auto roll=math::RandomScaled(1);
            if(!(roll<0.67f))Act(mine,SoundCollisionAction::Slot10);
            else if(how==1||how==3||how==5||how==7)Act(mine,action,2);
            else Act(mine,SoundCollisionAction::Slot10);
            return;
        }
        if(share>0.75f)Act(mine,SoundCollisionAction::Slot14);
    }
    void Known(const Parties& p,float share) {
        auto* me=p.a?p.a:p.b;auto* mine=p.mineA?p.mineA:p.mineB;
        auto* role=me->role;if(!role)return;
        const int what=role->kind;
        if(what==1){Observe(2,-1,share);Act(mine,SoundCollisionAction::Slot1c8);
            if(s.phase!=0||s.pursuitMode!=2||!mine->active)return;
            Act(mine,SoundCollisionAction::Slot110);env.services.NotifyOthers(*mine);return;
        }
        if(what!=0)return;
        auto* other=me==p.a?p.b:p.a;if(!other)return;
        const bool lively=ActiveFactors(*other);Restart(mine);
        const bool rammed=Roadblock(*other,share),smacked=Smacked(*other);
        const int how=Classify(p,*me,*other);if(!how||!MayReport(mine,rammed,smacked,lively))return;
        Publish(mine,how,share);
    }
    void Award(SoundCollisionPart* part) {
        if(!part)return;
        (void)part->collectionKey;
        if(part->awardsPoints&&s.phase==2){const auto added=static_cast<unsigned>(env.services.SmackablePoints(part->attributeSource));s.points=std::bit_cast<int>(static_cast<unsigned>(s.points)+added);}
    }
    void Pieces(SoundCollisionPart* part,float level) {
        if(!env.services.Roadblock())return;
        auto* road=env.services.Roadblock();
        auto* first=road->first;
        if(!first||first==road->last)return;
        do{
            auto* piece=*first;
            if((!piece||!part?piece==part:piece->registry==part->registry)&&part){
                const unsigned collection=part->collectionKey;
                if(collection==0xca89ef8f){env.services.RoadblockImpact(0x10);auto* cop=env.services.ClosestCop(false,true);Observe(14,cop?cop->id:-1,level);}
                else env.services.RoadblockImpact(0x20);
            }
            ++first;
        }while(first!=road->last);
    }
    void PlayerParty(SoundCollisionRole* role,float level) {
        if(!role)return;
        const int what=role->kind;
        if(what==0){Observe(6,-1,level);return;}
        if(what!=1&&what!=4)return;
        Observe(7,-1,level);auto* cop=env.services.ClosestCop(true,true);const int id=cop?cop->id:-1;
        if(role->vehicleKind!=env.tractorKind&&role->vehicleKind!=env.trailerKind)Observe(7,id,level);
        else if(level>=s.tuning->vehicleThreshold)Observe(12,id,level);
        if(level>=s.tuning->vehicleThreshold)s.hitCount=std::bit_cast<int>(static_cast<unsigned>(s.hitCount)+1u);
    }
    void Player(const Parties& p) {
        auto* player=env.services.PlayerNode();if(!player)return;
        SoundCollisionNode* chosen;
        if(Same(player,p.a))chosen=p.a;else{if(!Same(player,p.b))return;chosen=p.b;}
        auto* mine=chosen->role;if(!mine)return;
        auto* party=p.b;if(mine->owner->key!=e.keyA)party=p.a;
        auto* part=party?party->part:nullptr;auto* role=party?party->role:nullptr;
        const float level=Share(true);
        auto* owner=mine->owner;const unsigned id=owner->key;
        const float closing=F(Length(id==e.keyA?e.velocityA:e.velocityB));
        const auto top=mine->owner->body->topSpeed;
        const auto ratio=closing>0?R(top/closing):1;
        if(ratio<R(1.0-s.tuning->speedLoss))s.crashTick=env.worldClock;
        Award(part);Pieces(part,level);PlayerParty(role,level);
    }
    void Dispatch() {
        const auto square=R(R(R(Calculation(e.magnitude[0])*e.magnitude[0])+R(Calculation(e.magnitude[1])*e.magnitude[1]))+R(Calculation(e.magnitude[2])*e.magnitude[2]));
        if(square<env.magnitudeSquaredThreshold)return;
        const auto p=Resolve();if(!p.a&&!p.b)return;
        const float share=Share();
        const int kind=static_cast<int>(e.kind<<29)>>29;
        if(kind==2){Crash(p);return;}
        if(kind!=1||static_cast<unsigned short>(p.found)==2)return;
        if(static_cast<unsigned short>(p.found)==1)Known(p,share);else Player(p);
    }
};
}
void InitializeSoundAICollisionMagnitudeSquaredThreshold(volatile float& destination) {
    destination = std::bit_cast<float>(0x4132cfdfu);
}
void SoundAICollisionController::OnCollision(SoundCollisionState& state,SoundCollisionEnvironment& env,const SoundCollisionEvent& event) {
    math::WithPrecision([&]<class Real>{ Collision<Real>{state,env,event}.Dispatch(); });
}
} // namespace nfs::audio
#endif
