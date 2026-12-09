#pragma once

namespace nfs::lua {

// Script access to engagement permissions and the selected zone-menu activity.
class ScriptEngagementControl final {
public:
    static bool IsActiveMenuGate(void* record);
    static unsigned char AllowEvents();
    static unsigned char AllowMenuGates();
    static unsigned char AllowSafehouse();
    static void PerformZoneMenuAction(void* activity);
};

} // namespace nfs::lua
