#include "game/file/streams/registry.h"
#include "game/file/descriptors/registry.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "game/file/streams/static_streams.h"
#include "game/runtime/process_shutdown.h"

namespace nfs::file {
namespace {
constexpr int kStandardInputCapacity = 0x1000;
alignas(16) constinit char standardInputBuffer[kStandardInputCapacity]{};
}  // namespace

constinit StaticStreamArray staticStreams{
    {standardInputBuffer, 0, standardInputBuffer, 0x101, 0, {}, kStandardInputCapacity, nullptr},
    {nullptr, 0, nullptr, 2, 1, {}, 0, nullptr},
    {nullptr, 0, nullptr, 2, 2, {}, 0, nullptr}
};

int StreamRegistry::Initialize() {
    int& wanted = SlotCount();
    if (wanted == 0) wanted = 0x200;
    else if (wanted < 20) wanted = 20;
    Stream**& table = Table();
    table = static_cast<Stream**>(memory::runtime::AllocateZeroed(static_cast<unsigned>(wanted), 4));
    if (!table) {
        wanted = 20;
        table = static_cast<Stream**>(memory::runtime::AllocateZeroed(static_cast<unsigned>(wanted), 4));
        if (!table) return 0x1a;
    }
    auto& streams = StaticStreams();
    for (unsigned index = 0; index < kStaticStreamCount; ++index)
        Record(index) = &streams[index];
    for (int index = 0; index < 3; ++index) {
        const int native = DescriptorRegistry::Record(index).nativeHandle;
        if (native == -1 || native == 0)
            streams[index].file = -1;
    }
    return 0;
}
void StreamRegistry::Shutdown() {
    FlushOutputStreams();
    if (runtime::ProcessShutdown::IsReturningToCaller()) CloseAll();
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007c9240, nfs::file::StreamRegistry::Initialize);
NFS_DIAGNOSTIC_CODE(0x007c9240, nfs::file::StreamRegistry::Initialize);
NFS_BIND_CODE(0x007c9370, nfs::file::StreamRegistry::Shutdown);
NFS_DIAGNOSTIC_CODE(0x007c9370, nfs::file::StreamRegistry::Shutdown);
