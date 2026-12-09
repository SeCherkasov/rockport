#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/ai/pursuit/pursuit_support_settings.h"
#include "core/field.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

unsigned RawWord(const void* source, unsigned offset) {
    unsigned result;
    __builtin_memcpy(&result, static_cast<const unsigned char*>(source) + offset, 4);
    return result;
}
// The fourth component is native scratch. Each FMUL result is rounded
// separately before placement (41f3c6/41f747).
void ReverseSupportHeading(float* heading) {
    asm volatile("flds 0(%[heading])\n\t"
                 "fmuls %[flip]\n\tfstps 0(%[heading])\n\t"
                 "flds 4(%[heading])\n\t"
                 "fmuls %[flip]\n\tfstps 4(%[heading])\n\t"
                 "flds 8(%[heading])\n\t"
                 "fmuls %[flip]\n\tfstps 8(%[heading])\n\t"
                 "flds 12(%[heading])\n\t"
                 "fmuls %[flip]\n\tfstps 12(%[heading])"
                 : : [heading] "r"(heading),
                     [flip] "m"(NFS_OBJ(earlySharedFloatNegativeOne)) : "st", "memory");
}
}

struct AICopManager::SupportDeployment {
    cop::SupportDeploymentArguments* arguments;
    cop::SupportAssignment* assignment;
    float (*positions)[4];
    float (*headings)[4];
    bool leader;
    float travelled;
    unsigned reach;
};

bool AICopManager::FindSupportPositions(SupportDeployment& group) {
    group.assignment = group.arguments->assignment;
    const int initialCount = group.assignment->count;
    void** cursor = group.assignment->cars;
    if (cursor == cursor + initialCount) return false;
    unsigned index = 0;
    for (;;) {
        int attempt = 0;
        for (;;) {
            if (group.leader) {
                asm volatile("flds %[behind]\n\tfadds %[travelled]\n\t"
                             "fmuls %[flip]\n\tfstps %[reach]\n\t"
                             "flds %[travelled]\n\tfadds %[step]\n\t"
                             "fstps %[travelled]"
                             : [reach] "=m"(group.reach),
                               [travelled] "+m"(group.travelled)
                             : [behind] "m"(cop::SupportSettings().baseSpawnDistance),
                               [flip] "m"(NFS_OBJ(earlySharedFloatNegativeOne)),
                               [step] "m"(NFS_OBJ(earlySharedFloatTen)) : "st", "memory");
            } else {
                asm volatile("flds %[farthest]\n\tfsubs %[travelled]\n\t"
                             "fstps %[reach]\n\tflds %[travelled]\n\t"
                             "fadds %[step]\n\tfstps %[travelled]"
                             : [reach] "=m"(group.reach),
                               [travelled] "+m"(group.travelled)
                             : [farthest] "m"(cop::SupportSettings().maximumSpawnReach),
                               [step] "m"(NFS_OBJ(earlySharedFloatTen)) : "st", "memory");
            }
            if (FindPursuitSpawnPosition(group.arguments->target, group.positions[index],
                                        group.headings[index], group.reach) != 0)
                break;
            if (++attempt == 8) return false;
        }
        ++index;
        ++cursor;
        group.assignment = group.arguments->assignment;
        const int count = group.assignment->count;
        void** const first = group.assignment->cars;
        if (cursor == first + count) return true;
    }
}

void AICopManager::ActivateSupportVehicles(SupportDeployment& group) {
    group.assignment = group.arguments->assignment;
    void** cursor = group.assignment->cars;
    const int initialCount = group.assignment->count;
    if (cursor == cursor + initialCount) return;
    unsigned index = 0;
    do {
        void* const vehicle = *cursor;
        cop::TableOf<cop::VehicleTable>(vehicle).reset(vehicle);
        void* const mover = cop::TableOf<cop::VehicleTable>(vehicle).ai(vehicle);
        ReverseSupportHeading(group.headings[index]);
        cop::TableOf<cop::SupportMoverTable>(mover).pose(
            mover, group.positions[index], group.headings[index]);
        if (group.leader) {
            void* const driver = stl::SortedFindValue8(cop::Registry(mover),
                                                      CodeAddress(0x004038e0u));
            const float* const source = cop::TableOf<cop::SupportDriverTable>(driver).position(driver);
            float carried[3];
            // Native MOVs snapshot the three words before activate().
            StoreWord(carried, 0, RawWord(source, 0));
            StoreWord(carried, 4, RawWord(source, 4));
            StoreWord(carried, 8, RawWord(source, 8));
            cop::TableOf<cop::SupportMoverTable>(mover).activate(mover);
            cop::TableOf<cop::SupportDriverTable>(driver).offset(driver, carried);
            cop::TableOf<cop::SupportDriverTable>(driver).mode(driver, 1);
        } else {
            cop::TableOf<cop::SupportMoverTable>(mover).activate(mover);
        }
        void* const target = group.arguments->target;
        cop::TableOf<cop::PursuitTable>(target).attach(target, vehicle);
        activeCars = static_cast<int>(static_cast<unsigned>(activeCars) + 1u);
        ++cursor;
        ++index;
        group.assignment = group.arguments->assignment;
        const int count = group.assignment->count;
        void** const first = group.assignment->cars;
        if (cursor == first + count) break;
    } while (true);
}

unsigned char AICopManager::DeployHeavySupportArgument(cop::SupportDeploymentArguments& arguments) {
    float positions[5][4];
    float headings[5][4];
    // The fourth word of each heading is native scratch, not zero-filled.
    asm volatile("" : "=m"(headings));
    SupportDeployment group{&arguments, nullptr, positions, headings, false, 60.0f, 0};
    if (!FindSupportPositions(group)) return 0;
    ActivateSupportVehicles(group);
    auto& assignment = *group.assignment;
    cop::SupportRequest* const request = assignment.request;
    assignment.state = 2;
    assignment.duration = request->duration;
    return 1;
}

unsigned char AICopManager::DeployLeaderSupportArgument(cop::SupportDeploymentArguments& arguments) {
    float positions[3][4];
    float headings[3][4];
    asm volatile("" : "=m"(headings));
    SupportDeployment group{&arguments, nullptr, positions, headings, true, 0.0f, 0};
    if (!FindSupportPositions(group)) return 0;
    ActivateSupportVehicles(group);
    auto& assignment = *group.assignment;
    cop::SupportRequest* const request = assignment.leaderRequest;
    assignment.state = 2;
    assignment.duration = request->duration;
    return 1;
}
unsigned char AICopManager::DeployHeavySupport(void* target, cop::SupportAssignment& assignment) {
    cop::SupportDeploymentArguments arguments{target, &assignment};
    return DeployHeavySupportArgument(arguments);
}
unsigned char AICopManager::DeployLeaderSupport(void* target, cop::SupportAssignment& assignment) {
    cop::SupportDeploymentArguments arguments{target, &assignment};
    return DeployLeaderSupportArgument(arguments);
}
}  // namespace nfs::ai
