#pragma once

namespace nfs::attrib { struct UGroup; }

namespace nfs::world {
// Publishes the RN tables and owns the bookkeeping block until Shutdown.
class RoadNetworkLoader final {
public:
    static void Initialize(); // 789980: cdecl0, no semantic return value
    static void Shutdown();   // 76D770: release bookkeeping, cdecl0

private:
    static void ClearPublishedSizes();
    static bool PublishHeader(const void* header);
    static void PublishTable(attrib::UGroup* group, unsigned tag,
                             volatile unsigned& destination);
    static void FinishRoadOverrides();
};
} // namespace nfs::world
