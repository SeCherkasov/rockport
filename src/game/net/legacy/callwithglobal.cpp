#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/net/original_data/objects.h"

namespace nfs::shape7 {

// One global is handed to one function, and its answer is the answer.
template <auto Global, unsigned Target>
unsigned CallWithGlobal() {
    return CodeAt<unsigned(void*)>(Target)(
        *reinterpret_cast<void**>(Global.Address()));
}

}  // namespace nfs::shape7

namespace {

NFS_BIND_CODE(0x0078b220, nfs::shape7::CallWithGlobal<NFS_COPY_LOCATION(bss_009B417C), 0x83faf0u>);
NFS_DIAGNOSTIC_CODE(0x0078b220, nfs::shape7::CallWithGlobal<NFS_COPY_LOCATION(bss_009B417C), 0x83faf0u>);

}  // namespace
