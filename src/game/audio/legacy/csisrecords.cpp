#include "game/audio/banks/csis_instance_registry.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int NFS_THISCALL ReleaseChain_831182(void* self);
int Notify_831696(void* handle, void* event);
}  // namespace nfs::audio



// More of the library that already fills src/game/audio/banks/csisbanks.cpp: the
// bodies between 0x00830F27 and 0x00832FF5 that batch left behind.
//
// Three groups of state tie them together. The registry pair at 0x009C29D4
// and 0x009C29D8 with its guard byte at 0x009C29DE is what 0x00830F8C hands
// an object to; the sorted array whose base is 0x009C2C10 and whose length is
// 0x009C2C1C is what the three binary searches walk; and the eight
// record/owner pairs at 0x009C2A60 are what 0x00832C1D goes over. The record
// format is the one src/game/audio/banks/csisbanks.cpp describes -- a header whose bytes size the
// variable-length blocks behind it -- and most of the small bodies here are
// one step past that header.
//
// Where a callee is already ours it is called by name: an OriginalAt onto an
// address we have replaced comes straight back to us, and `make abi` says so.
// That covers 0x00831029, 0x0083103A and 0x0081962E, all three replaced
// elsewhere, and 0x00830F27, replaced right here.

namespace nfs::audio {
int ReleaseRegistryMutex();
int WaitRegistryMutex();
}  // namespace nfs::audio

namespace nfs::audio {
// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ReleaseRegistryMutexFn = decltype(::nfs::audio::ReleaseRegistryMutex);

// 0x00831A2A. The registry mutex around one call to 0x00831696. Both halves
// of the guard are ours already, so they are reached by name; what the guarded
// call answers is what goes back, and the release's own answer is dropped.
int Guarded_831a2a(void* first, void* second) {
    nfs::audio::WaitRegistryMutex();
    const int answer =
        ::nfs::Named<int(void*, void*)>(&::nfs::audio::Notify_831696)(first, second);
    ::nfs::Named<ReleaseRegistryMutexFn>(&::nfs::audio::ReleaseRegistryMutex)();
    return answer;
}

// 0x00831782, twenty-six bytes and ninety-eight callers -- the same guard
// around 0x00831182, but thiscall: the object arrives in ecx, nothing is
// pushed, and the `ret` is bare. The guarded body drains the list at +0x0c,
// calling the slot at +0x08 of each entry until it stops answering non-zero,
// and then hands the object to 0x00830EAB; it ends on `xor eax,eax`, so the
// answer this wrapper carries out through esi is always zero. Written as it is
// written rather than as `return 0` because the zero is the guarded body's,
// not this one's.
int NFS_THISCALL Guarded_831782(void* self) {
    nfs::audio::WaitRegistryMutex();
    const int answer = ::nfs::Named<int NFS_THISCALL(void*)>(&::nfs::audio::ReleaseChain_831182)(self);
    ::nfs::Named<ReleaseRegistryMutexFn>(&::nfs::audio::ReleaseRegistryMutex)();
    return answer;
}

// 0x0083198B and 0x0083179C, thirty-two bytes each, seventy and forty-nine
// callers: the same registry mutex, this time around a body that takes one
// stack word. Both are thiscall with `ret 0x4`, and both carry the guarded
// call's answer across the release in esi.
//
// The first target is the resident-directory record lookup; the second is
// Forward_8311c6. Both answers are held across the mutex release.
int NFS_THISCALL Guarded_83198b(void* self, void* argument) {
    nfs::audio::WaitRegistryMutex();
    const int answer =
        MessageBankDirectoryLookup::FindRecord(self, argument);
    ::nfs::Named<ReleaseRegistryMutexFn>(&::nfs::audio::ReleaseRegistryMutex)();
    return answer;
}

int NFS_THISCALL Guarded_83179c(void* self, void* argument) {
    nfs::audio::WaitRegistryMutex();
    const int answer =
        MessageBankNodeLists::Notify(self, argument);
    ::nfs::Named<ReleaseRegistryMutexFn>(&::nfs::audio::ReleaseRegistryMutex)();
    return answer;
}




}  // namespace nfs::audio

NFS_BIND_CODE(0x00831a2a, nfs::audio::Guarded_831a2a);
NFS_DIAGNOSTIC_CODE(0x00831a2a, nfs::audio::Guarded_831a2a);
NFS_BIND_CODE(0x00831782, nfs::audio::Guarded_831782);
NFS_DIAGNOSTIC_CODE(0x00831782, nfs::audio::Guarded_831782);
NFS_BIND_CODE(0x0083198b, nfs::audio::Guarded_83198b);
NFS_DIAGNOSTIC_CODE(0x0083198b, nfs::audio::Guarded_83198b);
NFS_BIND_CODE(0x0083179c, nfs::audio::Guarded_83179c);
NFS_DIAGNOSTIC_CODE(0x0083179c, nfs::audio::Guarded_83179c);
