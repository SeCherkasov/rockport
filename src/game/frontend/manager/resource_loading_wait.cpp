#include "game/file/archives/resource_file.h"
#include "game/file/file_storage.h"
#include "game/frontend/manager/resources.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}

namespace nfs::frontend {
namespace {
using YieldFn = unsigned(unsigned milliseconds);
} // namespace

// 662770,36B: native cdecl0/RET0. Service first, then read pending words
// in their original short-circuit order; each new round reloads the state.
__attribute__((force_align_arg_pointer))
void FrontendResources::WaitForPendingLoads() {
    for (;;) {
        ::nfs::file::ResourceLoading::Service();
        if (::nfs::file::PendingResourceCount() == 0 &&
            ::nfs::file::DeferredCallbackCount() == 0u) {
            return;
        }
        ::nfs::Named<YieldFn>(&::nfs::file::THREAD_yield)(8u);
    }
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00662770, nfs::frontend::FrontendResources::WaitForPendingLoads);
NFS_DIAGNOSTIC_CODE(0x00662770, nfs::frontend::FrontendResources::WaitForPendingLoads);
