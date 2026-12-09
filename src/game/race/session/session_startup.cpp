#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/race/session/session_startup.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/link/reporting_runtime.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
using THREAD_yieldFn = unsigned(unsigned milliseconds);
}  // namespace nfs::file
namespace nfs::frontend {
void NFS_THISCALL SetIfZero_7412a0(void* self);
}  // namespace nfs::frontend
namespace nfs::str {
int Format(char* destination, const char* format, ...);
using FormatFn = int(char* destination, const char* format, ...);
}  // namespace nfs::str

namespace nfs::race {
namespace session_startup_detail {
constinit int clientCarCount = 1;
alignas(8) constinit unsigned serverPeerAddress = 0;
}  // namespace session_startup_detail

namespace {
int ReadClientCarCount() {
    return static_cast<const volatile int&>(ClientCarCountSetting());
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using CopyNameFn = void*(void*, const char*);
using WrapPairFn = void(void*, void*);
using CloseFn = void NFS_THISCALL(void*);
}  // namespace

// Original 0x0056C3E0: cdecl0, void, plain RET, native four-byte stack.
// Complete the existing startup branch by starting the link, publishing its
// records, waiting for the signed count and closing the existing gate.
// Keep the complete inline record alive until the whole operation returns.
void CompleteSessionStartup() {
    net::ReportingPeerRecord record;

    ::nfs::net::NetworkLinkRuntime::Start(reinterpret_cast<::nfs::net::OnlineSessionRuntimePrefix*>(::nfs::net::SessionRingOwner::GlobalAddress()));
    while (net::ReportingRuntime::LocalPeerWord() == 0) {
        ::nfs::Named<::nfs::file::THREAD_yieldFn>(&::nfs::file::THREAD_yield)(0);
    }

    const unsigned peerLimit = static_cast<unsigned>(ReadClientCarCount()) + 1u;
    auto* const reporting = net::ReportingRuntime::Global();
    net::NetworkLinkRuntime::StartReporting(
        reporting, __builtin_bit_cast(int, peerLimit), 0, 0);

    if (Global<void*>(NFS_AT(networkServerMode)) != nullptr) {
        const unsigned mode = net::ReportingRuntime::LocalPeerWord();
        net::ReportingRuntime::SubmitLocalPeer(net::ReportingRuntime::Global(), mode, 3);
    } else {
        CodeAt<CopyNameFn>(0x00460c70u)(
            record.name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0710)));
        auto& serverAddress = ServerPeerAddressSetting();
        const auto& liveAddress = static_cast<const volatile unsigned&>(serverAddress);
        const unsigned peer = liveAddress;
        record.first = peer;
        record.second = peer;
        ::nfs::CodeAt<WrapPairFn>(0x0083ffa0u)(record.block, &serverAddress);
        const unsigned mode = liveAddress;
        net::ReportingRuntime::SubmitPairedPeer(net::ReportingRuntime::Global(), &record, mode, 3);
    }

    // The bound is a volatile read: the empty-asm barrier of opaque.h is
    // transparent to GCC 16's optimizers, and -O3 peeled and unrolled the
    // three steps into own literals (base+4, base+8) that the image never
    // names; a volatile count keeps one indexed addressing on the base
    // alone, as the original does (make consts, 2 October 2026).
    volatile unsigned* const slots = reinterpret_cast<volatile unsigned*>(NFS_AT(configuredClientAddresses));
    volatile int slotCount = 3;
    for (int index = 0; index < slotCount; ++index) {
        if (slots[index] == 0u) {
            continue;
        }
        ::nfs::Named<::nfs::str::FormatFn>(&::nfs::str::Format)(
            record.name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0704)), index);
        const unsigned peer = slots[index];
        record.first = peer;
        record.second = peer;
        ::nfs::CodeAt<WrapPairFn>(0x0083ffa0u)(record.block, &record);
        net::ReportingRuntime::PostPeerRecord(net::ReportingRuntime::Global(), &record);
    }

    // 56C4F9/56C51C compare the two DWORDs as signed values.
    while (__builtin_bit_cast(int, net::ReportingRuntime::PeerCount(
               net::ReportingRuntime::Global())) < ReadClientCarCount()) {
        ::nfs::Named<::nfs::file::THREAD_yieldFn>(&::nfs::file::THREAD_yield)(0);
    }
    ::nfs::Named<CloseFn>(&::nfs::frontend::SetIfZero_7412a0)(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));
}

}  // namespace nfs::race

NFS_BIND_CODE(0x0056c3e0, nfs::race::CompleteSessionStartup);
NFS_DIAGNOSTIC_CODE(0x0056c3e0, nfs::race::CompleteSessionStartup);
