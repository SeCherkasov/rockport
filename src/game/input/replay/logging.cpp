#include "game/thread/thread_handle.h"
#include "game/input/replay/session.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/input/original_data/objects.h"

namespace nfs::str { unsigned Length(const char* text); }

namespace nfs::input {
// The logging callback records its terminator on the logging thread only.
bool JoylogPutString_6606e0(void*, const char* text) {
    if (!thread::ThreadHandle::IsCurrent(nullptr)) return false;
    const int length = static_cast<int>(str::Length(text));
    auto& total = *reinterpret_cast<unsigned*>(NFS_AT(bss_00926014));
    total += static_cast<unsigned>(length);
    if (length < 0x40000) {
        replay::CurrentSession().RecordBytes(
            reinterpret_cast<const signed char*>(text), length + 1, 0xb);
    }
    return false;
}
}
NFS_BIND_CODE(0x006606e0, nfs::input::JoylogPutString_6606e0);
NFS_DIAGNOSTIC_CODE(0x006606e0, nfs::input::JoylogPutString_6606e0);
