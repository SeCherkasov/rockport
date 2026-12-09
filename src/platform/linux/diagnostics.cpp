#include "core/config.h"
#include "core/log.h"
#include "platform/win32/collidewatch.h"
#include "platform/win32/strmtrap.h"

#include <cstdint>

// SDL consumes the state byte count of these legacy request records. Object
// enumeration is supplied by the SDL input boundary, not a DirectInput DLL.
struct InputDataFormat {
    std::uint32_t size;
    std::uint32_t objectSize;
    std::uint32_t flags;
    std::uint32_t dataSize;
    std::uint32_t objectCount;
    const void* objects;
};
static_assert(sizeof(InputDataFormat) == 24);
extern "C" {
extern const InputDataFormat c_dfDIKeyboard = {24, 16, 2, 256, 0, nullptr};
extern const InputDataFormat c_dfDIMouse2 = {24, 16, 2, 20, 0, nullptr};
extern const InputDataFormat c_dfDIJoystick2 = {24, 16, 1, 272, 0, nullptr};
}

namespace nfs {

bool StreamTrapOn() {
    static const bool reported = [] {
        if (StreamTrapEnabled())
            LogWarn("Linux: strmtrap diagnostics are unavailable");
        return true;
    }();
    (void)reported;
    return false;
}

bool CollideWatchOn() {
    static const bool reported = [] {
        if (CollideWatchDepthMilli() >= 0)
            LogWarn("Linux: collide diagnostics are unavailable");
        return true;
    }();
    (void)reported;
    return false;
}

void StartStreamTrap() { (void)StreamTrapOn(); }
void StartCollideWatch() { (void)CollideWatchOn(); }
void NoteStreamMade(void*, int, int, void*, const void*) {}
void NoteStreamFreed(void*, const void*) {}
void NoteCursorStored(void*, const void*) {}
void CheckAdvanceEntry(void*, const void*) {}
void ReportWalkOutside(void*, const void*, const void*) {}
void ReportContact(const float*, const float*, float, const void*, const void*, unsigned char) {}
void ReportBoxHit(const void*, const void*, const float*, const float*, float) {}
void NoteCollidePath(CollidePath) { (void)CollideWatchOn(); }
void ReportImpact(const void*, const void*) {}
void ReportBuild(const void*, const void*) {}
void NoteBody(const void*) {}
void NoteCarBorn() { (void)CollideWatchOn(); }
void NoteCarGone() {}
void NoteRenderable(const void*, unsigned, const void*) {}

}  // namespace nfs
