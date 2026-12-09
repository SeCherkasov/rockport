#if defined(__i386__)
#include "game/file/async/queued_file_read.h"
#include "game/file/async/queuedfile.h"
#include "game/file/bfile_system.h"
#include "game/runtime/frame.h"
#include "game/runtime/frame_time.h"
#include "game/time/clock.h"
#include "game/time/counter_calibration.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/original_data/objects.h"

namespace nfs::file {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
constinit const volatile float readClockOrigin = 0;
class Clock final : public game::FrameBudgetClock {
public:
    float Step() override {
        return game::ReadVideoTimingMode() != 0
            ? game::SimulationFrameTime(Global<float>(NFS_AT_INT(sharedFloatOneSixtieth)))
            : Global<float>(NFS_AT_INT(sharedFloat0p02));
    }
    unsigned Now() override { return time::ReadTicker(); }
    float Scale() override { return time::TickerMillisecondsPerTick(); }
    void Initialize() override { time::bInitTicker(60000); }
};
class Files final : public QueuedFileReadServices {
public:
    void* Open(const char* name, int mode, unsigned unread) override { return BFileSystem::Open(name, mode, unread); }
    int Length(void* p) override { return static_cast<BFile*>(p)->length; }
    void Position(void* p, int offset) override { static_cast<BFile*>(p)->position = offset; }
    void QueueRead(void* p, void* target, int bytes, QueuedFile& request) override {
        static_cast<BFile*>(p)->QueueRead(target, bytes, QueuedFile::ReadDone, &request);
    }
    int Pending(void* p) override { return static_cast<BFile*>(p)->pending; }
    void Orphan(void* p) override { static_cast<BFile*>(p)->orphan = 1; }
    void Destroy(void* p) override { static_cast<BFile*>(p)->Destroy(); }
    void Release(void* p) override { (*kPool)->ReleaseObject(p); }
};
}
void QueuedFile::BeginRead() {
    Clock clock;
    Files files;
    QueuedReadTiming timing{Global<int>(NFS_AT(bss_00925954)),
                           Global<unsigned>(NFS_AT(bss_00925958)), clock, readClockOrigin};
    BeginRead(timing, files);
}
} // namespace nfs::file
#endif
