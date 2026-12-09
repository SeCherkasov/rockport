#pragma once

namespace nfs::camera {

// A moment's marker name is resolved again when a selected marker is fetched.
// The range identifies the moment, without caching its name or count.
class CameraMomentMarkers {
public:
    explicit CameraMomentMarkers(int moment) : moment_(moment) {}
    unsigned Count() const;
    void* Find(const volatile int& incomingIndex) const;
    static unsigned CountForMoment(int moment);
private:
    int moment_;
};

struct __attribute__((may_alias)) CameraMarkerArguments {
    volatile int moment;
    volatile int index;
};
struct __attribute__((may_alias)) CameraSceneNameArguments {
    volatile unsigned key;
    char* volatile output;
};
static_assert(sizeof(CameraMarkerArguments) == 8);
static_assert(sizeof(CameraSceneNameArguments) == 8);

class CameraSceneDirectory {
public:
    static unsigned FindMoment(unsigned key);
    static unsigned WriteSceneName(CameraSceneNameArguments& incoming);
};

// cdecl compatibility fronts borrow the two original argument cells.
void* FindCameraMomentMarker(int moment, int index);
unsigned WriteCameraSceneName(unsigned key, char* output);
} // namespace nfs::camera
