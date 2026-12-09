#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/performance_upgrade_detail.h"

namespace nfs::frontend {

namespace {
constexpr unsigned kAcceptUpgrade = 0x406415e3u;
constexpr unsigned kRefreshUpgrade = 0x5a928018u;
constexpr unsigned kLeaveUpgrade = 0x911ab364u;
constexpr unsigned kOpenTuning = 0xe1fde1d1u;
}

int PerformanceUpgradeScreen::MapSlot(int value) const {
    if (value != 4)
        return value;
    switch (static_cast<const volatile PerformanceUpgradeScreen*>(this)->parts.category) {
        case 0x201:
            return 0x31;
        case 0x202:
            return 0x35;
        case 0x203:
            return 0x32;
        case 0x204:
            return 0x34;
        case 0x205:
            return 0x36;
        case 0x206:
            return 0x32;
        case 0x207:
            return 0x33;
        default:
            return value;
    }
}

void PerformanceUpgradeScreen::HandleMessage(const volatile unsigned* arguments) {
    const int count = CodeAt<int NFS_THISCALL(void*, int)>(0x0045d3a0u)(reinterpret_cast<unsigned char*>(&parts)+0x30, 0);
    const int difference = __builtin_bit_cast(int, static_cast<unsigned>(count)-static_cast<unsigned>(View(this)->parts.field_ec));
    const unsigned message = arguments[0];
    if (difference == 0 && message == kAcceptUpgrade)
        return;
    const unsigned third = arguments[3];
    const unsigned second = arguments[2];
    const unsigned first = arguments[1];
    parts.HandleMessage(message, reinterpret_cast<void*>(first), reinterpret_cast<void*>(second), reinterpret_cast<void*>(third));
    switch (message) {
        case kRefreshUpgrade: {
            auto* const item = static_cast<PerformanceUpgradeOption*>(Slot<void* NFS_THISCALL(void*)>(this, 0x18)(this));
            if (item == nullptr || Rejects(item) != 0)
                return;
            At<unsigned>(item, 0x20) = At<unsigned>(item, 0x20)&0xfu;
            RefreshSlot(this);
            return;
        }
        case kLeaveUpgrade:
            PostPackage(this, 0x587c018bu);
            return;
        case kOpenTuning: {
            const unsigned category = View(this)->parts.category;
            const unsigned subcategory = View(this)->parts.subcategoryWord;
            void* const target = Global<void*>(NFS_AT(data_00905EA8));
            ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*, void*, unsigned, int, int)>(Engine(), target, (category<<16)|subcategory, 0, 0);
            return;
        }
        default:
            return;
    }
}
} // namespace nfs::frontend
