#pragma once
#include "game/runtime/frame_timing_numeric.h"

namespace nfs::file {
struct QueuedFile;
struct QueuedReadTiming {
    const volatile int& frames;
    const volatile unsigned& started;
    game::FrameBudgetClock& clock;
    const volatile float& origin;
};
// The caller owns the stream and its completion lifetime. All operations are
// required; the numeric consumer reads live metadata through this boundary.
class QueuedFileReadServices {
public:
    virtual void* Open(const char* name, int mode, unsigned unread) = 0;
    virtual int Length(void* stream) = 0;
    virtual void Position(void* stream, int offset) = 0;
    virtual void QueueRead(void* stream, void* destination, int bytes, QueuedFile&) = 0;
    virtual int Pending(void* stream) = 0;
    virtual void Orphan(void* stream) = 0;
    virtual void Destroy(void* stream) = 0;
    virtual void Release(void* stream) = 0;
    virtual ~QueuedFileReadServices() = default;
};
} // namespace nfs::file
