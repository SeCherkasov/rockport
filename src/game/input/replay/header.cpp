#include "game/input/replay/session.h"
#include "platform/debug_break.h"
#include "game/memory/formatting/release_printf.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::replay { void* SynchronizeRuntimeParameters(); }

namespace nfs::str {
char* Copy(char*, const char*);
char* Concat(char* dst, const char* head, const char* tail);
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str

namespace nfs::replay {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace
void WriteReplayHeader() {
    auto& session = replay::CurrentSession();
    char version[0x40];
    char recorded[0x40];
    char build[0x200];
    str::Copy(build, Global<const char*>(NFS_AT(data_008F8690)));
    session.SyncTextBounded(build, 1, sizeof(build));
    if (session.IsPlaying())
        memory::ReleasePrintf(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A8EC8)), build);
    memory::ReleasePrintf(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A8EB8)),
        Global<const char*>(NFS_AT(data_008F8690)));
    str::Copy(
        version, reinterpret_cast<const char*>(NFS_AT(rdata_008A87A4)));
    str::Concat(
        version, version, reinterpret_cast<const char*>(NFS_AT(rdata_008A8EAC)));
    str::Concat(
        version, version, reinterpret_cast<const char*>(NFS_AT(rdata_008A8E8C, 0x1c)));
    if (session.IsRecording()) {
        session.SyncTextBounded(version, 1, sizeof(version));
    } else if (session.IsPlaying()) {
        session.SyncTextBounded(recorded, 1, sizeof(recorded));
        memory::ReleasePrintf(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A8E8C)), recorded);
        if (str::CompareNoCase(recorded, version) != 0) {
            if (BenchEnabled()) BenchFailure("replay version mismatch");
            memory::ReleasePrintf(
                reinterpret_cast<const char*>(NFS_AT(rdata_008A8E58)), recorded,
                version);
            ::nfs::platform::BreakIntoDebugger();
        }
    }
    memory::ReleasePrintf(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A8E48)), version);
    if (session.IsPlaying())
        SynchronizeRuntimeParameters();
    if (session.IsRecording())
        SynchronizeRuntimeParameters();
}

}  // namespace nfs::replay

namespace nfs::world {
void WriteJoylogFileHeader_6607d0() { replay::WriteReplayHeader(); }
}

NFS_BIND_CODE(0x006607d0, nfs::world::WriteJoylogFileHeader_6607d0);
NFS_DIAGNOSTIC_CODE(0x006607d0, nfs::world::WriteJoylogFileHeader_6607d0);
