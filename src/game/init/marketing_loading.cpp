#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/init/marketing_loading.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::frontend {
}

namespace nfs::init {
namespace {

// Only the fields used by the two loading steps are described here.
using LoadingStep = unsigned (*)();
struct LoadingFlow {
    LoadingStep volatile callback;
    unsigned volatile context;
    const char* volatile name;
    unsigned char unk_0c[8];
    unsigned char volatile scopeActive;
    unsigned char unk_15[11];
    unsigned volatile screenMode;
};
static_assert(offsetof(LoadingFlow, context) == 4);
static_assert(offsetof(LoadingFlow, name) == 8);
static_assert(offsetof(LoadingFlow, scopeActive) == 0x14);
static_assert(offsetof(LoadingFlow, screenMode) == 0x20);

LoadingFlow& Flow() {
    return *reinterpret_cast<LoadingFlow*>(NFS_AT(publishedGameFlow));
}

bool ResourcesReady() {
    return *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009258BD)) != 0;
}

}  // namespace

unsigned MarketingLoading::Poll() {
    if (ResourcesReady()) {
        return QueueScreen();
    }
    ArmWait();
    return 0;
}

void MarketingLoading::ArmWait() {
    auto& flow = Flow();
    if (flow.scopeActive != 0) {
        flow.scopeActive = 0;
    }
    flow.callback = &MarketingLoading::Poll;
    flow.name = reinterpret_cast<const char*>(NFS_AT(rdata_008A8D88));
    flow.context = 0;
}

unsigned MarketingLoading::ShowScreen() {
    return QueueScreen();
}

// Both native entries capture the engine first, then leave four words pending
// while publishing mode9. OpenScreen consumes those words with RET16. Its C++
// declaration is void; these native callers carry the complete raw EAX onward.
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
MarketingLoading::QueueScreen() {
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    unsigned result;
    asm volatile(
        "movl %c[engine], %%ecx\n\t"
        "pushl $0\n\tpushl $0\n\tpushl $15\n\tpushl %[package]\n\t"
        "movl $9, %c[mode]\n\tcall %P[open]"
        : "=a"(result)
        : [engine] "i"(NFS_AT(publishedFrontendController)),
          [package] "i"(NFS_AT(rdata_008A749C)),
          [mode] "i"(NFS_AT(publishedGameFlow) + offsetof(LoadingFlow, screenMode)),
          [open] "i"(&::nfs::frontend::screen_stack_entries::Switch)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006597f0, nfs::init::MarketingLoading::Poll);
NFS_DIAGNOSTIC_CODE(0x006597f0, nfs::init::MarketingLoading::Poll);
NFS_BIND_CODE(0x0064b850, nfs::init::MarketingLoading::ShowScreen);
NFS_DIAGNOSTIC_CODE(0x0064b850, nfs::init::MarketingLoading::ShowScreen);
