#include "game/net/sessions/runtime_storage.h"
#include "game/time/counter_calibration.h"
#include "game/time/clock.h"
#include "core/hook.h"
#include "platform/clock.h"
#include "core/original_data/shared/objects.h"

// Legacy entries preserve their original ABI and delegate native work to platform services.

namespace nfs::time {

// tick compatibility entries.
namespace detail {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace detail

// Legacy tick-count entries: 0x0084BCB0, 0x00866CC0, 0x008352B3, 0x007C4030.
unsigned TickCount() {
    return ::nfs::platform::MillisecondTicks();
}

// 0x0078B2C0 -- the same ticks less the epoch at 0x009B40D8.
unsigned NFS_THISCALL TicksSinceEpoch(void* /*self*/) {
    return TickCount() - detail::Global<unsigned>(NFS_AT_INT(networkClockEpoch));
}

// cyclecounter compatibility entries.
// 0x006BF9D0, 3 bytes. `rdtsc; ret`: the counter in edx:eax. Cdecl, `ret`.
unsigned long long ReadCycles_6bf9d0() {
    return ::nfs::platform::ProcessorCounter();
}

long long bGetTicker() {
    // Not initialised: the original reserves the two words and hands their
    // address straight to the import, which fills both.
    long long counter;
    ::nfs::platform::QueryPerformanceCounter(&counter);
    // The legacy signed shift reads CL only and fills both words with the
    // sign when CL is at least 64. C++20 signed right shift is arithmetic.
    const unsigned shift = ::nfs::time::TickerShift() & 0xffu;
    if (shift >= 64u) {
        return counter < 0 ? -1LL : 0LL;
    }
    return counter >> shift;
}

// Tick-count relays retain their address-specific instantiations.
// 0x0084BCB0 -- the tick count, no arguments, answer in eax.
using Tick84bcb0Fn = unsigned();

// 0x0083FE20, 0x0084DF00, 0x0084E750, 0x008511A0, 0x00858320:
// 5 bytes each. One instantiation per address.
template <unsigned Self>
unsigned RelayTick() {
    return ::nfs::Named<Tick84bcb0Fn>(&::nfs::time::TickCount)();
}

// kernelimports compatibility entries.
// 0x007C3F52, 6 bytes. QueryPerformanceFrequency (slot 0x00890180):
// 64-bit frequency out. stdcall, one word.
unsigned NFS_STDCALL QueryFrequency_7c3f52(void* frequency) {
    return ::nfs::platform::QueryPerformanceFrequency(frequency);
}

// 0x007C3F58, 6 bytes. QueryPerformanceCounter (slot 0x0089017C): 64-bit
// counter out. stdcall, one word.
unsigned NFS_STDCALL QueryCounter_7c3f58(void* counter) {
    return ::nfs::platform::QueryPerformanceCounter(counter);
}

// 0x007C3FAC, 6 bytes. Sleep (slot 0x008900DC): milliseconds. stdcall,
// one word, no answer.
void NFS_STDCALL Sleep_7c3fac(unsigned milliseconds) {
    ::nfs::platform::SleepMilliseconds(milliseconds);
}

}  // namespace nfs::time

NFS_BIND_CODE(0x0084bcb0, nfs::time::TickCount);
NFS_DIAGNOSTIC_CODE(0x0084bcb0, nfs::time::TickCount);
NFS_BIND_CODE(0x00866cc0, nfs::time::TickCount);
NFS_DIAGNOSTIC_CODE(0x00866cc0, nfs::time::TickCount);
NFS_BIND_CODE(0x008352b3, nfs::time::TickCount);
NFS_DIAGNOSTIC_CODE(0x008352b3, nfs::time::TickCount);
NFS_BIND_CODE(0x007c4030, nfs::time::TickCount);
NFS_DIAGNOSTIC_CODE(0x007c4030, nfs::time::TickCount);
NFS_BIND_CODE(0x0078b2c0, nfs::time::TicksSinceEpoch);
NFS_DIAGNOSTIC_CODE(0x0078b2c0, nfs::time::TicksSinceEpoch);
NFS_BIND_CODE(0x006bf9d0, nfs::time::ReadCycles_6bf9d0);
NFS_DIAGNOSTIC_CODE(0x006bf9d0, nfs::time::ReadCycles_6bf9d0);
NFS_BIND_CODE(0x0045ce40, nfs::time::bGetTicker);
NFS_DIAGNOSTIC_CODE(0x0045ce40, nfs::time::bGetTicker);
NFS_BIND_CODE(0x0083fe20, nfs::time::RelayTick<0x0083fe20u>);
NFS_DIAGNOSTIC_CODE(0x0083fe20, nfs::time::RelayTick<0x0083fe20u>);
NFS_BIND_CODE(0x0084df00, nfs::time::RelayTick<0x0084df00u>);
NFS_DIAGNOSTIC_CODE(0x0084df00, nfs::time::RelayTick<0x0084df00u>);
NFS_BIND_CODE(0x0084e750, nfs::time::RelayTick<0x0084e750u>);
NFS_DIAGNOSTIC_CODE(0x0084e750, nfs::time::RelayTick<0x0084e750u>);
NFS_BIND_CODE(0x008511a0, nfs::time::RelayTick<0x008511a0u>);
NFS_DIAGNOSTIC_CODE(0x008511a0, nfs::time::RelayTick<0x008511a0u>);
NFS_BIND_CODE(0x00858320, nfs::time::RelayTick<0x00858320u>);
NFS_DIAGNOSTIC_CODE(0x00858320, nfs::time::RelayTick<0x00858320u>);
NFS_BIND_CODE(0x007c3f52, nfs::time::QueryFrequency_7c3f52);
NFS_DIAGNOSTIC_CODE(0x007c3f52, nfs::time::QueryFrequency_7c3f52);
NFS_BIND_CODE(0x007c3f58, nfs::time::QueryCounter_7c3f58);
NFS_DIAGNOSTIC_CODE(0x007c3f58, nfs::time::QueryCounter_7c3f58);
NFS_BIND_CODE(0x007c3fac, nfs::time::Sleep_7c3fac);
NFS_DIAGNOSTIC_CODE(0x007c3fac, nfs::time::Sleep_7c3fac);
