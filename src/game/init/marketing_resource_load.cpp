#include "game/runtime/flow/manager.h"
#include "game/init/marketing_resource_load.h"
#include "game/init/marketing_loading.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::file {
void* Create_65fd30(const char* name, unsigned second, unsigned third,
                    unsigned fourth, unsigned fifth);
unsigned NFS_THISCALL BeginLoad_6616f0(void* file, unsigned callback, unsigned context);
}

namespace nfs::init {
namespace {

using LoadingStep = unsigned (*)();
// Only the existing fields touched by this loading step are described.
struct LoadingFlow {
    LoadingStep volatile callback;
    unsigned volatile context;
    const char* volatile name;
    unsigned char unk_0c[8];
    unsigned char volatile scopeActive;
};
static_assert(offsetof(LoadingFlow, context) == 4);
static_assert(offsetof(LoadingFlow, name) == 8);
static_assert(offsetof(LoadingFlow, scopeActive) == 0x14);

LoadingFlow& Flow() {
    return *reinterpret_cast<LoadingFlow*>(NFS_AT(publishedGameFlow));
}

}  // namespace

unsigned MarketingResourceLoad::Start() {
    const unsigned requestResult = RequestResource();
    return ArmWait(requestResult);
}

// Create's five outgoing words are retired before the callback/context pair.
// BeginLoad is called even when Create returns null, exactly as in the native
// step. Its complete EAX is held for the final native AL-only replacement.
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
MarketingResourceLoad::RequestResource() {
    const volatile unsigned frameAnchor = 0;
    unsigned result;
    asm volatile(
        "lea %[frame], %%eax\n\t"
        "pushl $0\n\tpushl $0\n\tpushl $0\n\tpushl $1\n\tpushl %[file]\n\t"
        "call %P[create]\n\taddl $20, %%esp\n\t"
        "pushl $0\n\tpushl %[ready]\n\tmovl %%eax, %%ecx\n\tcall %P[begin]"
        : "=a"(result)
        : [frame] "m"(frameAnchor), [file] "i"(NFS_AT(rdata_008A8F74)),
          [ready] "i"(&MarketingResourceLoad::MarkReady),
          [create] "i"(&file::Create_65fd30), [begin] "i"(&file::BeginLoad_6616f0)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

unsigned MarketingResourceLoad::ArmWait(unsigned requestResult) {
    auto& flow = Flow();
    const unsigned char active = flow.scopeActive;
    if (active != 0) {
        flow.scopeActive = 0;
    }
    flow.callback = &MarketingLoading::Poll;
    flow.name = reinterpret_cast<const char*>(NFS_AT(rdata_008A8D88));
    flow.context = 0;
    // Native MOV AL preserves the high 24 bits returned by BeginLoad. The
    // conditional immediate-zero store does not overwrite the held old byte.
    return (requestResult & 0xffffff00u) | active;
}

void MarketingResourceLoad::MarkReady() {
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009258BD)) = 1;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00662c40, nfs::init::MarketingResourceLoad::Start);
NFS_DIAGNOSTIC_CODE(0x00662c40, nfs::init::MarketingResourceLoad::Start);
NFS_BIND_CODE(0x0064b880, nfs::init::MarketingResourceLoad::MarkReady);
NFS_DIAGNOSTIC_CODE(0x0064b880, nfs::init::MarketingResourceLoad::MarkReady);
