#include "game/audio/device/compatibility.h"
#include "core/hook.h"
#include "platform/audio.h"
#include "platform/window.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "platform/files.h"

// Legacy entries preserve their original ABI and delegate native work to platform services.

namespace nfs::audio {

// dsoundimport compatibility entries.
// 0x00860F92, 6 bytes. DirectSoundCreate (dsound.dll ordinal 1, slot
// 0x00890028): device GUID, interface out, outer unknown; answers the
// HRESULT. Called from 0x008205C5 and 0x00820762 with three pushes and no
// cleanup. stdcall, three words.

long NFS_STDCALL DirectSoundCreate_860f92(const void* device, void** out,
                                          void* outer) {
    return ::nfs::platform::audio::OpenOutputDevice(device, out, outer);
}

// dsoundimport2 compatibility entries.
// 0x00860F8C, 6 bytes. DirectSoundCaptureCreate (dsound.dll ordinal 6,
// slot 0x00890024): device GUID, interface out, outer unknown; answers
// the HRESULT. Called from 0x008202B6 (the voice capture open,
// OpenCapture_8201ff) after three pushes -- null, 0x009C22C8, null -- and
// the answer tested. stdcall, three words.

long NFS_STDCALL DirectSoundCaptureCreate_860f8c(const void* device,
                                                 void** out, void* outer) {
    return ::nfs::platform::audio::OpenCaptureDevice(device, out, outer);
}

// userimports compatibility entries.
// 0x00862062, 6 bytes. GetDesktopWindow (slot 0x0089036C). stdcall, no
// words.
void* NFS_STDCALL GetDesktopWindow_862062() {
    return ::nfs::platform::window::Desktop();
}

// 0x00862068, 6 bytes. GetForegroundWindow (slot 0x00890370). stdcall,
// no words.
void* NFS_STDCALL GetForegroundWindow_862068() {
    return ::nfs::platform::window::Foreground();
}

// timeimports compatibility entries.
// 0x00862080, 6 bytes. timeGetTime (slot 0x008903E8). stdcall, no words.
unsigned NFS_STDCALL TimeGetTime_862080() {
    return ::nfs::platform::MultimediaTicks();
}

// 0x00862086, 6 bytes. timeEndPeriod (slot 0x008903E4). stdcall, one
// word.
unsigned NFS_STDCALL TimeEndPeriod_862086(unsigned period) {
    return ::nfs::platform::EndTimerPeriod(period);
}

// 0x0086208C, 6 bytes. timeBeginPeriod (slot 0x008903EC). stdcall, one
// word.
unsigned NFS_STDCALL TimeBeginPeriod_86208c(unsigned period) {
    return ::nfs::platform::BeginTimerPeriod(period);
}

// kernelimports compatibility entries.
// 0x0085D4E2, 6 bytes. VirtualProtect (slot 0x00890294): address, size,
// new protection, old protection out. stdcall, four words.

unsigned NFS_STDCALL VirtualProtect_85d4e2(void* address, unsigned size,
                                           unsigned protect,
                                           unsigned* old) {
    return ::nfs::platform::ProtectMemory(address, size, protect,
                                                 old);
}

// 0x0085D590, 6 bytes. CreateMutexA (slot 0x00890158): attributes,
// initial owner, name. stdcall, three words.

void* NFS_STDCALL CreateMutexA_85d590(void* attributes, unsigned owner,
                                      const char* name) {
    return ::nfs::platform::CreateMutex(attributes, owner,
                                                     name);
}

// 0x0085D596, 6 bytes. ReleaseMutex (slot 0x00890154): mutex. stdcall,
// one word.
unsigned NFS_STDCALL ReleaseMutex_85d596(void* mutex) {
    return ::nfs::platform::ReleaseMutex(mutex);
}

// commimports compatibility entries.
// 0x0085D5BA, 6 bytes. WaitCommEvent (slot 0x0089013C): port, event mask
// out, OVERLAPPED. stdcall, three words.
unsigned NFS_STDCALL WaitCommEvent_85d5ba(void* port, unsigned* mask,
                                          void* overlapped) {
    return ::nfs::platform::files::WaitSerialEvent(port, mask, overlapped);
}

// 0x0085D5C0, 6 bytes. GetOverlappedResult (slot 0x00890138): handle,
// OVERLAPPED, bytes out, wait flag. stdcall, four words.
unsigned NFS_STDCALL GetOverlappedResult_85d5c0(void* handle,
                                                void* overlapped,
                                                unsigned* done,
                                                unsigned wait) {
    return ::nfs::platform::files::GetOverlappedResult(handle, overlapped,
                                                    done, wait);
}

// 0x0085D5C6, 6 bytes. SetCommMask (slot 0x00890134): port, mask.
// stdcall, two words.
unsigned NFS_STDCALL SetCommMask_85d5c6(void* port, unsigned mask) {
    return ::nfs::platform::files::SetSerialMask(port, mask);
}

// 0x0085D5D2, 6 bytes. PurgeComm (slot 0x0089012C): port, flags.
// stdcall, two words.
unsigned NFS_STDCALL PurgeComm_85d5d2(void* port, unsigned flags) {
    return ::nfs::platform::files::PurgeSerial(port, flags);
}

// 0x0085D5D8, 6 bytes. SetCommState (slot 0x00890128): port, DCB.
// stdcall, two words.
unsigned NFS_STDCALL SetCommState_85d5d8(void* port, void* dcb) {
    return ::nfs::platform::files::SetSerialState(port, dcb);
}

// 0x0085D5DE, 6 bytes. GetCommState (slot 0x00890124): port, DCB out.
// stdcall, two words.
unsigned NFS_STDCALL GetCommState_85d5de(void* port, void* dcb) {
    return ::nfs::platform::files::GetSerialState(port, dcb);
}

// 0x0085D5E4, 6 bytes. SetCommConfig (slot 0x00890120): port, COMMCONFIG,
// its size. stdcall, three words.
unsigned NFS_STDCALL SetCommConfig_85d5e4(void* port, void* config,
                                          unsigned size) {
    return ::nfs::platform::files::SetSerialConfig(port, config, size);
}

// 0x0085D5EA, 6 bytes. GetCommConfig (slot 0x0089011C): port, COMMCONFIG
// out, its size in/out. stdcall, three words.
unsigned NFS_STDCALL GetCommConfig_85d5ea(void* port, void* config,
                                          unsigned* size) {
    return ::nfs::platform::files::GetSerialConfig(port, config, size);
}

// 0x0085D5F0, 6 bytes. SetCommTimeouts (slot 0x00890118): port,
// COMMTIMEOUTS. stdcall, two words.
unsigned NFS_STDCALL SetCommTimeouts_85d5f0(void* port, void* timeouts) {
    return ::nfs::platform::files::SetSerialTimeouts(port, timeouts);
}

// 0x0085D5F6, 6 bytes. SetupComm (slot 0x00890114): port, input queue
// size, output queue size. stdcall, three words. The db range is the six
// bytes; `cc` padding follows up to 0x0085D600.
unsigned NFS_STDCALL SetupComm_85d5f6(void* port, unsigned in_size,
                                      unsigned out_size) {
    return ::nfs::platform::files::SetupSerialQueues(port, in_size, out_size);
}

// cyclecounter compatibility entries.
// 0x00866CD0, 42 bytes (no caller or reference survives in the image, so
// the answer is kept whole). `rdtsc` goes to a local quadword, low word
// first; the two halves are then read back crosswise -- eax the high half
// ([esp+0x8]), edx the low ([esp+0x4]) -- and stored in that order, the
// high half at +0x0 and the low at +0x4 of the one stack word. Leaves eax
// the high half and edx the low. cdecl, bare `ret`.
unsigned long long ReadCycleCounter_866cd0(unsigned* out) {
    const unsigned long long stamp = ::nfs::platform::ProcessorCounter();
    const unsigned low = static_cast<unsigned>(stamp);
    const unsigned high = static_cast<unsigned>(stamp >> 32);
    out[0] = high;
    out[1] = low;
    return (static_cast<unsigned long long>(low) << 32) | high;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00860f92, nfs::audio::DirectSoundCreate_860f92);
NFS_DIAGNOSTIC_CODE(0x00860f92, nfs::audio::DirectSoundCreate_860f92);
NFS_BIND_CODE(0x00860f8c, nfs::audio::DirectSoundCaptureCreate_860f8c);
NFS_DIAGNOSTIC_CODE(0x00860f8c, nfs::audio::DirectSoundCaptureCreate_860f8c);
NFS_BIND_CODE(0x00862062, nfs::audio::GetDesktopWindow_862062);
NFS_DIAGNOSTIC_CODE(0x00862062, nfs::audio::GetDesktopWindow_862062);
NFS_BIND_CODE(0x00862068, nfs::audio::GetForegroundWindow_862068);
NFS_DIAGNOSTIC_CODE(0x00862068, nfs::audio::GetForegroundWindow_862068);
NFS_BIND_CODE(0x00862080, nfs::audio::TimeGetTime_862080);
NFS_DIAGNOSTIC_CODE(0x00862080, nfs::audio::TimeGetTime_862080);
NFS_BIND_CODE(0x00862086, nfs::audio::TimeEndPeriod_862086);
NFS_DIAGNOSTIC_CODE(0x00862086, nfs::audio::TimeEndPeriod_862086);
NFS_BIND_CODE(0x0086208c, nfs::audio::TimeBeginPeriod_86208c);
NFS_DIAGNOSTIC_CODE(0x0086208c, nfs::audio::TimeBeginPeriod_86208c);
NFS_BIND_CODE(0x0085d4e2, nfs::audio::VirtualProtect_85d4e2);
NFS_DIAGNOSTIC_CODE(0x0085d4e2, nfs::audio::VirtualProtect_85d4e2);
NFS_BIND_CODE(0x0085d590, nfs::audio::CreateMutexA_85d590);
NFS_DIAGNOSTIC_CODE(0x0085d590, nfs::audio::CreateMutexA_85d590);
NFS_BIND_CODE(0x0085d596, nfs::audio::ReleaseMutex_85d596);
NFS_DIAGNOSTIC_CODE(0x0085d596, nfs::audio::ReleaseMutex_85d596);
NFS_BIND_CODE(0x0085d5ba, nfs::audio::WaitCommEvent_85d5ba);
NFS_DIAGNOSTIC_CODE(0x0085d5ba, nfs::audio::WaitCommEvent_85d5ba);
NFS_BIND_CODE(0x0085d5c0, nfs::audio::GetOverlappedResult_85d5c0);
NFS_DIAGNOSTIC_CODE(0x0085d5c0, nfs::audio::GetOverlappedResult_85d5c0);
NFS_BIND_CODE(0x0085d5c6, nfs::audio::SetCommMask_85d5c6);
NFS_DIAGNOSTIC_CODE(0x0085d5c6, nfs::audio::SetCommMask_85d5c6);
NFS_BIND_CODE(0x0085d5d2, nfs::audio::PurgeComm_85d5d2);
NFS_DIAGNOSTIC_CODE(0x0085d5d2, nfs::audio::PurgeComm_85d5d2);
NFS_BIND_CODE(0x0085d5d8, nfs::audio::SetCommState_85d5d8);
NFS_DIAGNOSTIC_CODE(0x0085d5d8, nfs::audio::SetCommState_85d5d8);
NFS_BIND_CODE(0x0085d5de, nfs::audio::GetCommState_85d5de);
NFS_DIAGNOSTIC_CODE(0x0085d5de, nfs::audio::GetCommState_85d5de);
NFS_BIND_CODE(0x0085d5e4, nfs::audio::SetCommConfig_85d5e4);
NFS_DIAGNOSTIC_CODE(0x0085d5e4, nfs::audio::SetCommConfig_85d5e4);
NFS_BIND_CODE(0x0085d5ea, nfs::audio::GetCommConfig_85d5ea);
NFS_DIAGNOSTIC_CODE(0x0085d5ea, nfs::audio::GetCommConfig_85d5ea);
NFS_BIND_CODE(0x0085d5f0, nfs::audio::SetCommTimeouts_85d5f0);
NFS_DIAGNOSTIC_CODE(0x0085d5f0, nfs::audio::SetCommTimeouts_85d5f0);
NFS_BIND_CODE(0x0085d5f6, nfs::audio::SetupComm_85d5f6);
NFS_DIAGNOSTIC_CODE(0x0085d5f6, nfs::audio::SetupComm_85d5f6);
NFS_BIND_CODE(0x00866cd0, nfs::audio::ReadCycleCounter_866cd0);
NFS_DIAGNOSTIC_CODE(0x00866cd0, nfs::audio::ReadCycleCounter_866cd0);
