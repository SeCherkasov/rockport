#include "game/runtime/startup_services.h"
#include "game/runtime/render_startup_switches.h"
#include "game/runtime/process_shutdown.h"
#include "game/file/filesystem/data_location.h"
#include "game/time/clock.h"
#include "game/input/diagnostics/input_diagnostics.h"
#include "game/memory/heap/general_heap.h"
#include "game/string/byte_string.h"
#include "game/thread/main_thread_handle.h"
#include "game/thread/periodic_timer.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstdint>

namespace nfs::game {

unsigned StartupServices::Initialize(int argc, char** argv) {
    time::InitializeDefaultTicker();
    memory::GeneralHeap::Initialize();
    input::InputDiagnostics::Initialize();
    thread::MainThreadHandle::Capture();
    thread::PeriodicTimer::Start(100);
    file::GameDataLocation::Initialize();
    const unsigned mediaReply = file::GameDataLocation::WaitForMedia();
    if (static_cast<unsigned char>(mediaReply) == 0) {
        runtime::ProcessShutdown::Run(0, 1, 0);
    }
    if (argc <= 1) return mediaReply;

    const int first = str::bytes::Compare(
        argv[1], StartupSwitches().forceAdapterSelection);
    if (first == 0) {
        *reinterpret_cast<std::uint32_t*>(NFS_AT(bss_00982C34)) = 1u;
        return static_cast<unsigned>(first);
    }
    const int second = str::bytes::Compare(
        argv[1], StartupSwitches().disableShaderTechniques);
    if (second == 0) {
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(data_008FAD9C)) = 0;
    }
    return static_cast<unsigned>(second);
}
}  // namespace nfs::game
