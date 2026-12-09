#pragma once
namespace nfs::replay {
// New BJV5/BAI5 only. Old streams and ordinary interactive playback are unchanged.
bool BenchAudioRequested();
bool BenchAudioReady();
unsigned BenchAudioExchange(unsigned kind, unsigned value);
void BenchAudioBlocked(unsigned long long nanoseconds);
void BenchAudioTransport(unsigned producedBytes, unsigned consumedBytes, unsigned silenceBytes);
unsigned BenchAudioTicks(unsigned kind);
// Failure-only: release a held SDL transport lock before exit-host cleanup.
#ifdef NFS_NATIVE_LINUX
void AbortBenchAudioTransport();
// Sample external device ingress once; getters reuse the accepted owner snapshot.
void CaptureBenchAudioDeviceInputs();
#else
inline void AbortBenchAudioTransport() {}
inline void CaptureBenchAudioDeviceInputs() {}
#endif
}
namespace nfs::audio { void ServiceBenchAudioStep(unsigned tick); }

namespace nfs::replay {
// B6-only nested movie fetch scope. No native block is substituted or released.
struct BenchAudioFetchScope { unsigned serial=0, polls=0; bool progressed=false; };
void BeginBenchAudioFetch(BenchAudioFetchScope&);
void ServiceBenchAudioFetch(BenchAudioFetchScope&);
void EndBenchAudioFetch(BenchAudioFetchScope&);
#ifdef NFS_NATIVE_LINUX
bool BenchAudioTransportIdle();
bool BenchAudioMutexAvailableForNested(unsigned handle);
#else
inline bool BenchAudioTransportIdle() { return true; }
inline bool BenchAudioMutexAvailableForNested(unsigned) { return true; }
#endif
}
namespace nfs::audio { bool BenchAudioStepActive(); bool BenchAudioNestedLibraryIdle(); }
