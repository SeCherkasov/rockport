#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::init {

// Known prefix of the adapter whose feedback subobject starts at +8.
// This is borrowed storage; neither allocation size nor lifecycle is claimed.
struct __attribute__((may_alias)) InputChannelAdapter {
    int channel;
    unsigned unk_04;
    unsigned feedbackTable;

    void RestoreFeedback();
};

static_assert(offsetof(InputChannelAdapter, feedbackTable) == 8);

// Startup/menu access to the existing steering device and I/O directory.
// Every stage reacquires the provider that the native entry reacquired.
class InputDeviceService final {
public:
    static void Poll();
    static bool HasDevice(int channel);
    static bool IsReady(int channel);
};

}  // namespace nfs::init
