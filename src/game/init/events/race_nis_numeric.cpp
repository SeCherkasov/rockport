#include "game/init/events/race_nis_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/vectors/vector_products.h"
#include "game/math/vectors/vector_constants.h"
#include "game/math/scalar/tableangle.h"
#include "game/sim/clock.h"
#include "platform/runtime_cleanup.h"
#include "core/hash.h"
#include <bit>
#include <cstring>
namespace nfs::str { int CompareNoCase(const char*,const char*); }
namespace nfs::init {
namespace {
using Number=math::Calculation;
template<class Real> Number R(Number value) { return math::RoundCalculation<Real>(value); }
float F(Number value) { return math::StoreCalculation32(value); }
unsigned Read(const void* object,unsigned offset) { unsigned word; std::memcpy(&word,static_cast<const char*>(object)+offset,4);return word; }
template<class Real> bool Nearby(RaceNISRuntime& runtime,void* player) {
    auto& owners=runtime.owners;
    auto* begin=owners.Entries(); auto* cursor=begin;
    const unsigned count=owners.Count();
    if (cursor==begin+count) return false;
    for (;;) {
        void* entry;std::memcpy(&entry,cursor,sizeof entry);
        if (entry) {
            bool usable=owners.EntryEnabled(entry);
            if (usable) usable=owners.EntryTypeMatches(entry);
            void* ai=nullptr;
            if (usable) { ai=owners.EntryAI(entry);usable=ai!=nullptr; }
            if (usable) {
                void* holder=owners.AIHolder(ai);
                if (!holder || !owners.HolderActive(holder)) usable=false;
                else {
                    void* other=owners.HolderCar(holder);
                    if (!other) usable=false;
                    else { const int mine=owners.CarId(player);usable=owners.CarId(other)==mine; }
                }
            }
            if (usable) {
                float position[3],target[3];
                std::memcpy(position,owners.CarPosition(player),sizeof position);
                std::memcpy(target,owners.EntryPosition(entry),sizeof target);
                runtime.work.distance=F(math::geometry::Distance2D(position,target));
                void* body=owners.CarBody(player);
                if (!body) { if (runtime.work.distance<80) return true; }
                else {
                    float basis[3],direction[3];owners.BodyDirection(body,basis);
                    math::NormalisedDifference_410070(target,position,direction);
                    const Number dot=R<Real>(R<Real>(R<Real>(Number(direction[2])*basis[2])+
                        R<Real>(Number(direction[1])*basis[1]))+R<Real>(Number(direction[0])*basis[0]));
                    const Number limit=R<Real>(R<Real>(R<Real>(dot+1)*30)+20);
                    if (runtime.work.distance<limit) return true;
                }
            }
            begin=owners.Entries();
        }
        const unsigned freshCount=owners.Count();
        ++cursor;
        if (cursor==begin+freshCount) return false;
    }
}
}
bool RaceNISMomentAllowed(RaceNISRuntime& runtime) {
    return math::WithPrecision([&]<class Real>() {
        auto& owners=runtime.owners;
        if (owners.MomentForced()) return true;
        if (!owners.GameReady() || owners.FrontendBlocked() || owners.CameraBlending() || !owners.RacePermitsMoment()) return false;
        const Number recent=R<Real>(Number(sim::SimulationClock::ElapsedSeconds())-runtime.lastMoment);
        if (recent>2) return false;
        void* record=owners.PlayerRecord();if (!record) return false;
        if (void* first=owners.RecordAuxiliary(record))
            if (void* second=owners.AuxiliaryPlayer(first))
                if (owners.AuxiliaryBlocked(second)) return false;
        void* player=owners.PlayerCar(record);
        return player && Nearby<Real>(runtime,player);
    });
}
void PublishRaceNISStart(RaceNISEventView& event,RaceNISRuntime& runtime,void* scene) {
    math::WithPrecision([&]<class Real>() {
        auto& work=runtime.work;auto& owners=runtime.owners;
        unsigned hx=math::vectorConstants.ZeroVectorBits(0),hz=0x3f800000;
        work.position[0]=std::bit_cast<float>(hx);
        work.position[1]=std::bit_cast<float>(math::vectorConstants.ZeroVectorBits(1));
        work.position[2]=std::bit_cast<float>(math::vectorConstants.ZeroVectorBits(2));
        void* marker=event.marker;
        if (marker) {
            for(unsigned i=0;i<3;++i)work.position[i]=std::bit_cast<float>(Read(marker,0x28+i*4));
            hx=Read(marker,0x34);hz=Read(marker,0x3c);
        } else {
            void* record=owners.PlayerRecord();void* car=nullptr;
            if (record) car=owners.PlayerCar(record);
            if (car) {
                float matrix[16];owners.CarTransform(car,matrix);
                std::memcpy(work.position,matrix+12,sizeof work.position);
                hx=std::bit_cast<unsigned>(matrix[0]);hz=std::bit_cast<unsigned>(matrix[2]);
            }
        }
        const Number heading=R<Real>(Number(1)-math::TableAngleScrubbed(std::bit_cast<float>(hx),std::bit_cast<float>(hz)));
        const char* pre=event.preMovie;
        work.heading=F(heading);
        owners.PreMovie(scene,pre);
        const char* post=event.postMovie;
        owners.PostMovie(scene,post);
        owners.Start(scene,work.position,work.heading);
    });
}
void LaunchRaceNISEvent(RaceNISEventView& event,RaceNISRuntime& runtime) {
    const char* scene=event.scene;
    if (!scene || !*scene) return;
    auto& owners=runtime.owners;
    if (owners.DirectorActive()) return;
    unsigned kind=0;
    const char* type=event.sceneType;
    if (str::CompareNoCase(runtime.kindNames[0],type)==0) kind=2;
    else if (str::CompareNoCase(runtime.kindNames[1],event.sceneType)==0) kind=1;
    else if (str::CompareNoCase(runtime.kindNames[2],event.sceneType)==0) { if (!RaceNISMomentAllowed(runtime)) return;kind=4; }
    else if (str::CompareNoCase(runtime.kindNames[3],event.sceneType)==0) kind=0;
    else if (event.sceneType) return;
    owners.ClearPlaybackNames();
    void* handler=owners.CreateActivity(HashString(runtime.activityName),runtime.clearedPlaybackName);
    if (!handler) return;
    void* nis=owners.SceneInterface(handler);if (!nis) return;
    if (kind!=4) {
        const int available=owners.PlayerCarCount();const int count=available<8?available:8;
        void* car=owners.FirstPlayerCar();
        for(int i=0;i<count;++i){char name[0x60];owners.FormatCarName(name,runtime.carFormat,i+1);owners.AddCar(nis,HashString(name),car);car=owners.NextPlayerCar(car);}
    }
    PublishRaceNISStart(event,runtime,nis);
    const unsigned track=event.track;const char* name=event.scene;
    owners.Load(nis,kind,name,track);
    void* listener=owners.Listener();if(listener&&owners.ListenerActive(listener))owners.NotifyListener(listener);
}
namespace {
struct Construction { RaceNISEventView& event;RaceNISRuntime& runtime;RaceNISArguments& arguments;bool completed=false; };
void Construct(void* raw) {
    auto& work=*static_cast<Construction*>(raw);auto& event=work.event;auto& owners=work.runtime.owners;auto& args=work.arguments;
    event.charge=0x30;
    const char* scene=args.scene;void* marker=args.marker;
    event.vtable=work.runtime.eventVtable;event.marker=marker;
    char* text=owners.CopyText(event.owner,scene);
    const char* type=args.sceneType;event.scene=text;text=owners.CopyText(event.owner,type);
    const char* pre=args.preMovie;const unsigned track=args.track;event.sceneType=text;
    const unsigned player=args.player;event.player=player;event.track=track;
    event.preMovie=owners.CopyText(event.owner,pre);
    const char* post=args.postMovie;event.postMovie=owners.CopyText(event.owner,post);
    LaunchRaceNISEvent(event,work.runtime);work.completed=true;
}
void Unwind(void* raw) {auto& work=*static_cast<Construction*>(raw);if(!work.completed){work.completed=true;work.runtime.owners.UnwindEvent(work.event.owner);}}
}
void ConstructRaceNISEvent(RaceNISEventView& event,RaceNISRuntime& runtime,RaceNISArguments& args) {
    Construction work{event,runtime,args};platform::RunWithRuntimeCleanup(Construct,Unwind,&work);
}
}
