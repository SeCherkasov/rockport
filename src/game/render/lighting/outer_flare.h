#pragma once
#include "game/render/lighting/flare_numeric.h"
#include "game/render/scene/scene_view.h"
#include <cstddef>
namespace nfs::render {
    // Native rings carry full pointers alongside the unchanged scalar flare packet.
    struct FlareLink {
        FlareLink* volatile next;
        FlareLink* volatile previous;
        FlareRecord record;
        unsigned name;
    };
    struct WorldFlareGroup {
        float minimum[3],maximum[3];
        FlareLink head;
    };
    struct WorldFlareRegion {
        const short* identifiers;
        volatile short count;
    };
    struct WorldFlareSource {
        virtual WorldFlareRegion* FindRegion(const float* position)=0;
        virtual WorldFlareGroup* Section(unsigned identifier)=0;
        virtual ~WorldFlareSource()=default;
    };
    struct WorldFlareEnvironment {
        const volatile unsigned& enabled;
        const volatile int& flowState;
        const void* defaultWorld;
        WorldFlareSource& source;
        FlareEnvironment& flare;
    };
    struct WorldFlareArguments {
        SceneView* volatile view;
        volatile int kind;
    };
    class WorldFlareRenderer final {
        public:static void Render(WorldFlareEnvironment&,WorldFlareArguments&);
    };
    struct PooledFlareControl {
        unsigned count;
        unsigned gates[3];
    };
    struct PooledFlareState {
        static constexpr unsigned Capacity=50;
        PooledFlareControl control{};
        FlareRecord records[Capacity]{};
        unsigned viewMasks[Capacity]{};
        bool initialized{};
    };
    struct PooledFlareSource {
        virtual const float* Opacity()=0;
        virtual bool Hidden(int query)=0;
        virtual ~PooledFlareSource()=default;
    };
    struct PooledFlareEnvironment {
        PooledFlareState& pool;
        PooledFlareSource& source;
        const void* defaultWorld;
        FlareEnvironment& flare;
    };
    class PooledFlareRenderer final {
        public:     static void InitializeRecords(PooledFlareState&);
        static FlareRecord* TakeSlot(PooledFlareState&,unsigned viewMask);
        static void Render(PooledFlareEnvironment&,SceneView&);
    };
    // PlotAnchorMarks503830: both points share the first vector's reciprocal.
    void PlotSunAnchorMarks(PooledFlareState&,const float first[3],const float second[3],const float eye[3]);
}
