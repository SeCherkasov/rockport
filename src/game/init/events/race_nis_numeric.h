#pragma once
#include "game/math/calculation.h"
namespace nfs::init {
typedef void* RaceNISVtable __attribute__((may_alias));
struct RaceNISEventView {
    void* owner;
    RaceNISVtable volatile& vtable;
    volatile unsigned& charge;
    void* volatile& marker;
    const char* volatile& scene;
    const char* volatile& sceneType;
    volatile unsigned& player;
    volatile unsigned& track;
    const char* volatile& preMovie;
    const char* volatile& postMovie;
};
struct RaceNISArguments {
    void* volatile marker;
    const char* volatile scene;
    const char* volatile sceneType;
    volatile unsigned player;
    volatile unsigned track;
    const char* volatile preMovie;
    const char* volatile postMovie;
};
// Required owners supply registry, attribute, allocation and scene interfaces.
// Distances, directional limits, heading and outgoing scene commands are built here.
class RaceNISOwners {
public:
    virtual char* CopyText(void* event, const char*) = 0;
    virtual void UnwindEvent(void*) = 0;
    virtual bool DirectorActive() = 0;
    virtual bool MomentForced() = 0;
    virtual bool GameReady() = 0;
    virtual bool FrontendBlocked() = 0;
    virtual bool CameraBlending() = 0;
    virtual bool RacePermitsMoment() = 0;
    virtual void* PlayerRecord() = 0;
    virtual void* RecordAuxiliary(void*) = 0;
    virtual void* AuxiliaryPlayer(void*) = 0;
    virtual bool AuxiliaryBlocked(void*) = 0;
    virtual void* PlayerCar(void*) = 0;
    virtual void* const* Entries() = 0;
    virtual unsigned Count() = 0;
    virtual bool EntryEnabled(void*) = 0;
    virtual bool EntryTypeMatches(void*) = 0;
    virtual void* EntryAI(void*) = 0;
    virtual void* AIHolder(void*) = 0;
    virtual bool HolderActive(void*) = 0;
    virtual void* HolderCar(void*) = 0;
    virtual int CarId(void*) = 0;
    virtual const float* CarPosition(void*) = 0;
    virtual const float* EntryPosition(void*) = 0;
    virtual void* CarBody(void*) = 0;
    virtual void BodyDirection(void*, float*) = 0;
    virtual void ClearPlaybackNames() = 0;
    virtual void* CreateActivity(unsigned key, const void* context) = 0;
    virtual void* SceneInterface(void*) = 0;
    virtual int PlayerCarCount() = 0;
    virtual void* FirstPlayerCar() = 0;
    virtual void* NextPlayerCar(void*) = 0;
    virtual void FormatCarName(char* destination, const char* format, unsigned number) = 0;
    virtual void AddCar(void* scene, unsigned name, void* car) = 0;
    virtual void CarTransform(void*, float*) = 0;
    virtual void PreMovie(void* scene, const char*) = 0;
    virtual void PostMovie(void* scene, const char*) = 0;
    virtual void Start(void* scene, const float* position, float heading) = 0;
    virtual void Load(void* scene, unsigned kind, const char* name, unsigned track) = 0;
    virtual void* Listener() = 0;
    virtual bool ListenerActive(void*) = 0;
    virtual void NotifyListener(void*) = 0;
    virtual ~RaceNISOwners() = default;
};
struct RaceNISWork {
    float distance;
    float heading;
    float position[3];
};
struct RaceNISRuntime {
    RaceNISOwners& owners;
    const volatile float& lastMoment;
    const char* const* kindNames; // kind 2, 1, 4, 0, in the original test order.
    const char* activityName;
    const char* carFormat;
    const char* clearedPlaybackName;
    void* eventVtable;
    RaceNISWork& work;
};
bool RaceNISMomentAllowed(RaceNISRuntime&);
void PublishRaceNISStart(RaceNISEventView&, RaceNISRuntime&, void* scene);
void LaunchRaceNISEvent(RaceNISEventView&, RaceNISRuntime&);
void ConstructRaceNISEvent(RaceNISEventView&, RaceNISRuntime&, RaceNISArguments&);
#if defined(__i386__)
struct RaceNISEvent;
void RunRaceNISEventLegacy(RaceNISEvent&, RaceNISArguments&);
#endif
}
