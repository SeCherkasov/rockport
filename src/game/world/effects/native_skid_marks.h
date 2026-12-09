#pragma once
#include <array>
#include <cstdint>
#include <list>
#include <vector>
namespace nfs::world {
struct WorldQueryScene;
// Scenery coordinates: X/Y on the road, Z up. SkidSegment721FC0 retains
// its signed-byte offsets at a scale of1/64 and its original alpha byte.
class NativeSkidMarks final {
public:
    using Point=std::array<float,3>;using Maker=std::uintptr_t;
    struct Vertex {float x,y,z;std::uint32_t colour;float u,v;};
    struct View {
        void* context;
        bool (*visible)(void*,const Point& low,const Point& high);
        int (*boundsSize)(void*,const Point& low,const Point& high);
        int (*pointSize)(void*,const Point& centre,float size);
        unsigned frame;
    };
    explicit NativeSkidMarks(unsigned capacity=128):capacity_(capacity){}
    void SetCapacity(unsigned);
    void Emit(Maker,const Point&,const Point& offset,unsigned kind,float intensity,unsigned frame);
    struct WheelInput {
        std::array<float,16> pose;
        Point heading;
        bool grounded;
        float lateral,forward,width;
    };
    // VehicleWheelFrame746750 -> TireState745580, using suspension outputs.
    void ObserveWheel(Maker,const WheelInput&,const WorldQueryScene&,unsigned frame);
    void Stop(Maker);
    // StopAllSkids detaches emitters; already drawn marks remain in the pool.
    void StopAll();
    void BuildVertices(const View&,std::vector<Vertex>&);
    unsigned SetCount()const{return sets_.size();}
    unsigned ClanCount()const{return clans_.size();}
private:
    struct alignas(16) Segment {std::array<std::uint8_t,16> bytes{};};
    struct Set {
        Maker maker=0;unsigned kind=0,clan=0,count=0;
        std::uint64_t creation=0;
        Point direction{},low{},high{},centre{};float carried=0;
        std::array<Segment,8> segments;
    };
    struct Clan {unsigned key=0,stamp=0;Point low{},high{};};
    unsigned capacity_;std::uint64_t nextCreation_=0;
    std::list<Set> sets_;std::list<Clan> clans_;
    unsigned FindClan(const Point&,unsigned frame);
    std::list<Set>::iterator Create(Maker,const Point&,const Point&,unsigned,float,unsigned frame);
    bool Add(Set&,const Point&,const Point&,float);
};
}
