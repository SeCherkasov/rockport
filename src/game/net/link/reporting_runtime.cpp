#include "game/net/link/reporting_runtime.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
unsigned ReportingRuntime::LocalPeerWord() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009B417C));
}

ReportingRuntimePrefix* ReportingRuntime::Global() {
    auto* const flag = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009B9D28));
    auto* const runtime = reinterpret_cast<ReportingRuntimePrefix*>(NFS_AT(bss_009B9D14));
    if ((*reinterpret_cast<volatile unsigned char*>(flag) & 1u) == 0) {
        // 79F090 publishes the DWORD guard before clearing the prefix.
        *flag = *flag | 1u;
        auto* const fields = static_cast<volatile ReportingRuntimePrefix*>(runtime);
        fields->field_00 = nullptr;
        fields->field_04 = nullptr;
        fields->field_08 = nullptr;
        fields->field_0c = 0;
        fields->field_10 = 0;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(CodeAddress<void (*)()>(0x0088f110u));
    }
    return runtime;
}

unsigned NFS_THISCALL ReportingRuntime::PeerCount(void* runtime) {
    return static_cast<volatile ReportingRuntimePrefix*>(runtime)->field_0c;
}
} // namespace nfs::net

NFS_BIND_CODE(0x0079f090, nfs::net::ReportingRuntime::Global);
NFS_BIND_CODE(0x0078b210, nfs::net::ReportingRuntime::LocalPeerWord);
NFS_DIAGNOSTIC_CODE(0x0078b210, nfs::net::ReportingRuntime::LocalPeerWord);
NFS_DIAGNOSTIC_CODE(0x0079f090, nfs::net::ReportingRuntime::Global);
NFS_BIND_CODE(0x0078c2a0, nfs::net::ReportingRuntime::PeerCount);
NFS_DIAGNOSTIC_CODE(0x0078c2a0, nfs::net::ReportingRuntime::PeerCount);
