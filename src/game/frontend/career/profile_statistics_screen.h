#pragma once
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Table 89B214, factory allocation 0x2c. All virtual lifecycle/message slots
// are inherited; this owner adds the mode-selected statistics presentation.
struct __attribute__((may_alias)) ProfileStatisticsScreen {
    BaseScreen base;
    ProfileStatisticsScreen* Initialize(void* setup);
    static ProfileStatisticsScreen* Create(void* const volatile& setup);
private:
    struct Construction;
    struct Allocation;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    void PublishProfileName();
};
static_assert(sizeof(ProfileStatisticsScreen) == 0x2c);
} // namespace nfs::frontend
