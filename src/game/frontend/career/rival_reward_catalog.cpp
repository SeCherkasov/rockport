#include "game/frontend/career/rival_reward_catalog.h"
#include "game/string/string.h"

namespace nfs::frontend {
namespace {
constexpr unsigned kRewardCount = 21;

constinit RivalRewardRecord rewardRecords[kRewardCount] = {
    {1u, 0x4887f351u, 0xc61c8d3au, 0x140000b8u,
     0x946fd2efu, 0x862bfa1bu, 0x734a54cdu},
    {2u, 0x4f424e0fu, 0xc61c8d3au, 0x1aba5b76u,
     0x946fd2efu, 0x8ce654d9u, 0x734a54cdu},
    {3u, 0x6fea04c8u, 0xc61c8d3au, 0x972bb750u,
     0x946fd2efu, 0x081c7393u, 0x734a54cdu},
    {4u, 0x8e284227u, 0xc61c8d3au, 0x963cb08bu,
     0x946fd2efu, 0xe684e82eu, 0x734a54cdu},
    {5u, 0x00190eb6u, 0xc61c8d3au, 0x15a0581bu,
     0x946fd2efu, 0x87cc517eu, 0x734a54cdu},
    {6u, 0x7373f1efu, 0xc61c8d3au, 0x7ca5d234u,
     0x946fd2efu, 0x0bae16d7u, 0x734a54cdu},
    {7u, 0xd142d3e3u, 0xc61c8d3au, 0x047f128au,
     0x946fd2efu, 0x54c74a2du, 0x734a54cdu},
    {8u, 0xaf393dbau, 0x73272ed2u, 0x8d3ead36u,
     0x4f7990c7u, 0x44e9d2f9u, 0x2d078425u},
    {9u, 0xf375276eu, 0x73272ed2u, 0x7c9f56cau,
     0x4f7990c7u, 0x0ba79b6du, 0x2d078425u},
    {10u, 0xc51a4f62u, 0x73272ed2u, 0xacf029deu,
     0x4f7990c7u, 0x649b4fa1u, 0x2d078425u},
    {11u, 0xc19491ccu, 0x73272ed2u, 0x7ca4b8dbu,
     0x4f7990c7u, 0x0bacfd7eu, 0x2d078425u},
    {12u, 0x25a4375eu, 0x73272ed2u, 0x8e9f2dadu,
     0x4f7990c7u, 0xbf1f2090u, 0x2d078425u},
    {14u, 0xd35f04c0u, 0xe69d4f7cu, 0x420bae25u,
     0x4d3bf011u, 0xb437a788u, 0xdc884f2fu},
    {15u, 0xa9135927u, 0xe69d4f7cu, 0x00000000u,
     0x4d3bf011u, 0x00000000u, 0xdc884f2fu},
    {16u, 0x0db89e17u, 0xe69d4f7cu, 0x00000000u,
     0x4d3bf011u, 0x00000000u, 0xdc884f2fu},
    {13u, 0x8ba602fcu, 0xe69d4f7cu, 0x972b9e81u,
     0x4d3bf011u, 0x081c5ac4u, 0xdc884f2fu},
    {17u, 0x28d4fe33u, 0xbdaa5794u, 0xcdf089bau,
     0x9d8dcee9u, 0x7b0067ddu, 0x015bce87u},
    {18u, 0x67e2461du, 0xbdaa5794u, 0x692b39aau,
     0x9d8dcee9u, 0x163b17cdu, 0x015bce87u},
    {19u, 0x28d128d2u, 0xbdaa5794u, 0x7c9c5ddfu,
     0x9d8dcee9u, 0x0ba4a282u, 0x015bce87u},
    {20u, 0xb06c3d98u, 0xbdaa5794u, 0xa43fda9cu,
     0x9d8dcee9u, 0x5beb005fu, 0x015bce87u},
    {21u, 0x189f4ef0u, 0xbdaa5794u, 0x46148621u,
     0x9d8dcee9u, 0xfdbfabe4u, 0x015bce87u},
};

RivalRewardRecord* RewardRecords() {
    return rewardRecords;
}
} // namespace

// Lookup577590 uses separate names for backroom categories. For the other
// marker kinds the second name is ignored. These IDs are stored in the save.
unsigned RivalRewardCatalog::Kind(const char* type,const char* part) {
    if(str::CompareNoCase(type,"backroom")==0) {
        constexpr const char* parts[]{"brakes","engine","nos","induction","chassis",
            "tires","transmission","bodykit","hood","spoiler","rims","roofscoop",
            "hud","vinyls","decals","paint"};
        for(unsigned i=0;i<16;++i)if(str::CompareNoCase(part,parts[i])==0)return i+1;
    } else {
        constexpr const char* kinds[]{"out_of_jail_free","pink_slip","cash_bonus",
            "add_impound_box","release_car_from_impound"};
        for(unsigned i=0;i<5;++i)if(str::CompareNoCase(type,kinds[i])==0)return i+17;
    }
    return 0;
}

RivalRewardRecord* RivalRewardCatalog::Find(unsigned identifier) {
    auto* const records = RewardRecords();
    for (unsigned index = 0; index != kRewardCount; ++index) {
        if (static_cast<const volatile RivalRewardRecord&>(records[index]).identifier == identifier) {
            return &records[index];
        }
    }
    return nullptr;
}

}
