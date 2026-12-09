#include "game/net/sessions/online_manager_storage.h"
#include "game/net/legacy/onlinemanager.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/net/quantizers/quantizer_descriptor.h"
#include "game/runtime/exit_registry.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {

struct __attribute__((may_alias)) OnlineManagerStartupStorage {
    OnlineManager manager;
    IntQuantizerDescriptor144 integers[6];
    QuantizerDescriptor14C floats[11];
};
static_assert(offsetof(OnlineManagerStartupStorage, integers) == 0x11c);
static_assert(offsetof(OnlineManagerStartupStorage, floats) == 0x8b4);
static_assert(sizeof(OnlineManagerStartupStorage) == sizeof(copy::Bss_009B0FA0));

struct __attribute__((may_alias)) StartupWord {
    unsigned value;
};

void ResetWord(OnlineManager& manager, std::size_t offset) {
    auto* const bytes = reinterpret_cast<unsigned char*>(&manager);
    reinterpret_cast<volatile StartupWord*>(bytes + offset)->value = 0;
}

const char* Text(unsigned address) {
    return OpaqueAt<const char>(address);
}

// 0x734D80 describes the published slots in this order. Keep the names in
// their copied storage and retain the exact float bounds passed by the game.
void DescribeQuantizers(OnlineManagerStartupStorage& storage) {
    auto& integers = storage.integers;
    auto& floats = storage.floats;
    floats[2].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B46C4)), -4800.0f, 1792.0f, 0.01f);
    floats[3].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B46B0)), -15.0f, 300.0f, 0.01f);
    floats[4].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B469C)), -1664.0f, 4840.0f, 0.01f);
    floats[5].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B4688)), -125.0f, 125.0f, 0.1f);
    floats[6].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B4678)), -1.0f, 1.0f, 0.01f);
    floats[7].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B4668)), -0.5f, 0.5f, 0.0025f);
    floats[8].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B4650)), -25.0f, 25.0f, 0.1f);
    floats[9].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B463C)), -5.0f, 5.0f, 0.01f);
    floats[10].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B4628)), 0.0f, 1.0f, 0.15f);
    floats[1].DescribeByStep(
        Text(NFS_AT_INT(rdata_008B4614)), 0.0f, 5400.0f, 0.001f);

    integers[0].Describe(
        Text(NFS_AT_INT(rdata_008B4604)), 0, 0x8b);
    integers[2].Describe(
        Text(NFS_AT_INT(rdata_008B45F4)), 0, 0x3e80);
    integers[1].Describe(
        Text(NFS_AT_INT(rdata_008B45E4)), 0, 0x54);
    integers[3].Describe(
        Text(NFS_AT_INT(rdata_008B45D4)), 0, 3);
    integers[4].Describe(
        Text(NFS_AT_INT(rdata_008B45C4)), 0, 7);
    integers[5].Describe(
        Text(NFS_AT_INT(rdata_008B45B4)), 0, 0xf);

    floats[0].DescribeByBits(
        Text(NFS_AT_INT(rdata_008B45A4)), 0.0f, 14400.0f, 24);
}

// The original callback and both unwind maps reach only trivial quantizer
// destructors. Keep the exit-list position and the registration result.
void FinishOnlineManager() {}

// 0x740FF0 clears the manager both before descriptor construction and after
// describing it. The two passes overlap and cannot be merged.
void InitializeOnlineManager(OnlineManagerStartupStorage& storage) {
    OnlineManager& manager = storage.manager;
    volatile OnlineManager& fields = manager;
    fields.field_6c = 0;
    fields.field_70 = 0;
    fields.field_74 = 0;
    fields.readyStamp = 0;
    fields.field_7c = 0;
    fields.field_c8 = 0;
    fields.field_cc = 0;
    for (std::size_t offset = 0xd8; offset <= 0x100; offset += sizeof(unsigned)) {
        ResetWord(manager, offset);
    }
    fields.field_108 = 0;
    fields.hasEntries = 0;
    fields.field_112 = 0;

    for (auto& descriptor : storage.integers) {
        descriptor.Initialize();
    }
    for (auto& descriptor : storage.floats) {
        descriptor.Initialize();
    }

    fields.sessionKind = 0;
    ZeroWordsBlock(manager.name_words, 16);
    DescribeQuantizers(storage);

    fields.preferredParticipant = nullptr;
    fields.field_18 = 0;
    fields.pendingWork = 0;
    fields.clockEpoch = 0;
    fields.clockOffset = 0;
    ResetWord(manager, 0x3c);
    fields.field_6c = 0;
    fields.field_70 = 0;
    fields.field_74 = 0;
    fields.field_c8 = 0;
    fields.field_cc = 0;
    fields.readyStamp = 0;
    fields.field_110 = 0;
    fields.kindFiveMarked = 0;
    fields.field_119 = 0;
    for (auto& participant : fields.participants) {
        participant = nullptr;
    }
    fields.field_68 = 0;
    fields.field_48 = 0;
    fields.field_4c = 0;
    fields.field_50 = 0;
    fields.field_54 = 0;
    fields.field_58 = 0;
    fields.field_5c = 0;
    fields.field_60 = 0;
    fields.field_64 = 0;
}

}  // namespace

__attribute__((force_align_arg_pointer))
int OnlineManager::InitializeAtStartup() {
    auto& storage = *reinterpret_cast<OnlineManagerStartupStorage*>(NFS_AT(onlineManagerStorage));
    InitializeOnlineManager(storage);
    return runtime::ExitRegistry::RegisterAtExit(&FinishOnlineManager);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0088b470, nfs::net::OnlineManager::InitializeAtStartup);
NFS_DIAGNOSTIC_CODE(0x0088b470, nfs::net::OnlineManager::InitializeAtStartup);
