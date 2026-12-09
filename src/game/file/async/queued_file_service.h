#pragma once

#include "game/file/async/queuedfile.h"

namespace nfs::memory { struct SlotPool; }

namespace nfs::file {
class QueuedFileService {
public:
    static memory::SlotPool* InitializeRequestPool();
    static memory::SlotPool* RequestPool();
    static void ShutdownRequestPool();
    static void CheckCallbacks();
    static void StartLoads();
    static unsigned SetPriorityThreshold(unsigned threshold);
    static void RequeueByName(const char* name);
    static void BlockWhileBusy();
    static unsigned BlockUntilLoaded(unsigned waitWord);
    static int IsBusy();
    static void Queue(void* destination, const char* name, unsigned offset,
        unsigned bytes, unsigned done, void* context, const QueuedFileOptions* options);
    struct ReadCallbacks {
        void (*direct)(void* context);
        void (*queued)(void* context, int cancelled);
    };
    static unsigned QueueWithCallbacks(void* destination, const char* name, unsigned offset,
        unsigned bytes, ReadCallbacks callbacks, void* context, const QueuedFileOptions* options);
    // Legacy 660ee0 returns a request, pending count, pool pointer, or zero.
    static unsigned QueueCompatibility(void* destination, const char* name, unsigned offset,
        unsigned bytes, unsigned done, void* context, const QueuedFileOptions* options);
    static QueuedFile* QueueWithExtra(void* destination, const char* name,
        unsigned offset, unsigned bytes, unsigned done, void* context,
        unsigned extra, const QueuedFileOptions* options);

private:
    static memory::SlotPool*& RequestPoolSlot();
};
}  // namespace nfs::file
