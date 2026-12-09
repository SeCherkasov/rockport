#include "game/thread/event.h"
#include "game/thread/periodic_timer.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include <cstddef>

namespace nfs::thread {
namespace {
volatile EventStorage& Record(void* storage) {
    return *static_cast<volatile EventStorage*>(storage);
}
}  // namespace

// 0x007ECC4A: inspect the incoming storage cell only after the platform call.
bool Event::Create(void* volatile storage) {
    void* const handle = platform::CreateEvent(nullptr, 0, 0, nullptr);
    if (handle == nullptr) return false;
    Record(storage).handle = handle;
    return true;
}

int Event::Signal(void* storage) { return platform::SetEvent(Record(storage).handle); }
bool Event::IsSignalled(void* storage) {
    return platform::WaitForObject(Record(storage).handle, 0) == 0;
}
unsigned Event::Wait(void* storage) {
    return platform::WaitForObject(Record(storage).handle, 0xffffffffu);
}

// 0x007ECCA9: the rate callback precedes both original argument-cell reads.
int Event::WaitTicks(void* volatile storage, int volatile ticks) {
    const int rate = static_cast<int>(PeriodicTimer::Rate());
    const int milliseconds = static_cast<int>(static_cast<unsigned>(ticks) * 1000u) / rate;
    return platform::WaitForObject(Record(storage).handle,
                                   static_cast<unsigned>(milliseconds)) == 0 ? 1 : 0;
}
int Event::Close(void* storage) { return platform::CloseHandle(Record(storage).handle); }

}  // namespace nfs::thread

NFS_BIND_CODE(0x007ecc4a, nfs::thread::Event::Create);
NFS_DIAGNOSTIC_CODE(0x007ecc4a, nfs::thread::Event::Create);
NFS_BIND_CODE(0x007ecc6d, nfs::thread::Event::Signal);
NFS_DIAGNOSTIC_CODE(0x007ecc6d, nfs::thread::Event::Signal);
NFS_BIND_CODE(0x007ecc7e, nfs::thread::Event::IsSignalled);
NFS_DIAGNOSTIC_CODE(0x007ecc7e, nfs::thread::Event::IsSignalled);
NFS_BIND_CODE(0x007ecc96, nfs::thread::Event::Wait);
NFS_DIAGNOSTIC_CODE(0x007ecc96, nfs::thread::Event::Wait);
NFS_BIND_CODE(0x007ecca9, nfs::thread::Event::WaitTicks);
NFS_DIAGNOSTIC_CODE(0x007ecca9, nfs::thread::Event::WaitTicks);
NFS_BIND_CODE(0x007eccd3, nfs::thread::Event::Close);
NFS_DIAGNOSTIC_CODE(0x007eccd3, nfs::thread::Event::Close);
