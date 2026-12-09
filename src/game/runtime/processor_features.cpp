#include "game/thread/processor_identity_text.h"
#include "game/runtime/processor_features.h"
#include "core/hook.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {

// 0x007CE670: the processor flag does not prove that the OS enables XMM state.
__attribute__((target("sse2"), noipa)) void ExecuteSse2Instruction(void* result) {
    __asm__ volatile("movapd %%xmm1, %%xmm0" ::: "xmm0");
    *static_cast<int*>(result) = 1;
}

bool CanExecuteSse2() {
    int succeeded = 0;
    platform::RunWithRuntimeExceptionFilter(ExecuteSse2Instruction,
        [](void*, void*) { return 1; }, &succeeded);
    return succeeded != 0;
}

}  // namespace

ProcessorFeatures::Identity ProcessorFeatures::ReadIdentity() {
    Identity identity{};
    identity.signature = 0;
    identity.features = 0;
    reinterpret_cast<unsigned char*>(identity.vendor)[0] = 0;
    if (CpuId::ProbeRestoringFlags() != 0) {
        const CpuIdRegisters vendor = CpuId::Query(0, 0);
        identity.vendor[0] = vendor.ebx;
        identity.vendor[1] = vendor.edx;
        identity.vendor[2] = vendor.ecx;
        const CpuIdRegisters features = CpuId::Query(1, vendor.ecx);
        identity.signature = features.eax;
        identity.features = features.edx;
    }
    return identity;
}

bool ProcessorFeatures::IsAmdFamily15(const Identity& identity) {
    const auto* amd = ::nfs::thread::AmdVendor();
    if (str::CompareN(amd, reinterpret_cast<const char*>(identity.vendor), 12) != 0)
        return false;
    unsigned family = (identity.signature & 0xf00u) >> 8;
    if (family == 15)
        family += (identity.signature & 0x0ff00000u) >> 20;
    return family == 15;
}

int ProcessorFeatures::Initialize() {
    const Identity identity = ReadIdentity();
    auto* usable = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C5314));
    auto* preferred = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C5310));
    *usable = 0;
    *preferred = *usable;
    if ((identity.features & 0x04000000u) == 0)
        return 0;
    if (!CanExecuteSse2())
        return 0;
    *usable = 1;
    if (!IsAmdFamily15(identity))
        *preferred = 1;
    return 0;
}
} // namespace nfs::runtime

NFS_DIAGNOSTIC_CODE(0x007ce550, nfs::runtime::ProcessorFeatures::Initialize);
