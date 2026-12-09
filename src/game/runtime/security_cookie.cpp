#include "game/runtime/security_cookie.h"
#include "game/runtime/security_cookie_storage.h"
#include "platform/imports.h"
#include "core/original_data/shared/objects.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/original.h"

namespace nfs::runtime {
namespace {
using FileTime = void NFS_STDCALL(unsigned*);
using ProcessId = unsigned NFS_STDCALL();

volatile unsigned& Cookie() {
    return ::nfs::runtime::SecurityCookieWord();
}

unsigned* OutputWords(volatile CookieEntropyWords& words) {
    return const_cast<unsigned*>(&words.low);
}
}  // namespace

void SecurityCookie::FoldTimeAndIdentity(volatile CookieSeedFrame* frame) {
    FileTime* const readFileTime =
        *reinterpret_cast<FileTime**>(static_cast<int>(NFS_IMPORT_AT(GetSystemTimeAsFileTime)));
    readFileTime(OutputWords(frame->fileTime));
    frame->seed = frame->fileTime.low;
    frame->seed = frame->seed ^ frame->fileTime.high;

    ProcessId* const processId =
        *reinterpret_cast<ProcessId**>(static_cast<int>(NFS_IMPORT_AT(GetCurrentProcessId)));
    const unsigned process = processId();
    frame->seed = process ^ frame->seed;
    const unsigned thread = platform::CurrentThreadId();
    frame->seed = thread ^ frame->seed;
    const unsigned ticks = platform::MillisecondTicks();
    frame->seed = ticks ^ frame->seed;
}

unsigned SecurityCookie::FoldCounterAndPublish(volatile CookieSeedFrame* frame) {
    const unsigned counterReply = static_cast<unsigned>(
        platform::QueryPerformanceCounter(OutputWords(frame->counter)));
    frame->seed = frame->seed ^ frame->counter.low;
    const unsigned combined = frame->seed ^ frame->counter.high;
    frame->seed = combined;
    if (combined != 0u) {
        const unsigned answer = frame->seed;
        frame->selectedValue = answer;
        Cookie() = frame->selectedValue;
        return answer;
    }
    frame->selectedValue = 0xbb40e64eu;
    Cookie() = frame->selectedValue;
    return counterReply;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned SecurityCookie::InitializeIncoming(volatile CookieSeedFrame* frame,
                                            unsigned timeLow, unsigned timeHigh,
                                            unsigned counterLow,
                                            unsigned counterHigh) {
    // Native output cells have no initializer and the counter reply is ignored
    // for seeding. Define their C++ contents from transported original bits;
    // each provider still receives its original parent-frame output address.
    frame->fileTime.low = timeLow;
    frame->fileTime.high = timeHigh;
    frame->counter.low = counterLow;
    frame->counter.high = counterHigh;
    FoldTimeAndIdentity(frame);
    return FoldCounterAndPublish(frame);
}
}  // namespace nfs::runtime
