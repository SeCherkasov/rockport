#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// PassToRegistry, RegisterUnderMutex, ReleaseRegistryMutex, WaitRegistryMutex, zEAXSound2.obj.

// A mutex-guarded hand-off of one function pointer into the registry object
// at 0x009C29D8. Not the CRT's atexit: the lock is a Win32 mutex whose handle
// lives at 0x009C29CC, and the sink is the registry's third virtual. What the
// registry does with the pointer is not read and not guessed.
//
// The two imports go through the GAME's import table slots, exactly as the
// original reaches them -- 0x008902D0 is KERNEL32!WaitForSingleObject and
// 0x00890154 is KERNEL32!ReleaseMutex in its IAT -- so make consts sees the
// same addresses on both sides and no windows.h enters src/game.

namespace nfs::audio {
namespace detail {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using WaitFn = int NFS_STDCALL(void*, unsigned);
using ReleaseFn = int NFS_STDCALL(void*);
}  // namespace detail

// 0x00831029. Take the mutex; the wait's own result is discarded.
int WaitRegistryMutex() {
    ::nfs::platform::WaitForObject(
        detail::Global<void*>(NFS_AT_INT(bss_009C29CC)), 0xffffffffu);
    return 0;
}

// 0x00830FD1. Hand the function to the registry's third virtual, (fn, 0),
// which cleans its own two arguments; whatever it leaves in eax goes back to
// the caller unchanged.
int PassToRegistry(void* fn) {
    void* const registry = detail::Global<void*>(NFS_AT_INT(bss_009C29D8));
    unsigned const vtable = *reinterpret_cast<unsigned*>(registry);
    using SlotFn = int NFS_THISCALL(void*, void*, void*);
    return (*reinterpret_cast<SlotFn**>(vtable + 0x8))(registry, fn, nullptr);
}

// 0x0083103A. Let the mutex go; always answers zero.
int ReleaseRegistryMutex() {
    ::nfs::platform::ReleaseMutex(
        detail::Global<void*>(NFS_AT_INT(bss_009C29CC)));
    return 0;
}

// 0x00831682. The three above in a row -- and thirty-two thunks jump here,
// one per translation unit. Reached by name, never by address: all three
// carry our own jumps now. The middle answer is dropped, as the original
// drops it; the zero of the release is what goes back.
int RegisterUnderMutex(void* fn) {
    WaitRegistryMutex();
    PassToRegistry(fn);
    return ReleaseRegistryMutex();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00831029, nfs::audio::WaitRegistryMutex);
NFS_DIAGNOSTIC_CODE(0x00831029, nfs::audio::WaitRegistryMutex);
NFS_BIND_CODE(0x00830fd1, nfs::audio::PassToRegistry);
NFS_DIAGNOSTIC_CODE(0x00830fd1, nfs::audio::PassToRegistry);
NFS_BIND_CODE(0x0083103a, nfs::audio::ReleaseRegistryMutex);
NFS_DIAGNOSTIC_CODE(0x0083103a, nfs::audio::ReleaseRegistryMutex);
// Audio device initialization publishes this original callback address.
NFS_BIND_CODE(0x0081d780, nfs::audio::ReleaseRegistryMutex);
NFS_DIAGNOSTIC_CODE(0x0081d780, nfs::audio::ReleaseRegistryMutex);
NFS_BIND_CODE(0x00831682, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x00831682, nfs::audio::RegisterUnderMutex);
// The thirty-two translation-unit thunks, one bare jmp each.
NFS_BIND_CODE(0x004ac510, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004ac510, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004ac6d0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004ac6d0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004ac880, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004ac880, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004acb50, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004acb50, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004acd30, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004acd30, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004acf00, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004acf00, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004ad890, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004ad890, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004adc20, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004adc20, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004adfb0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004adfb0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d2f50, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d2f50, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d3400, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d3400, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d3710, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d3710, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d3a50, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d3a50, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d3dc0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d3dc0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d4170, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d4170, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d4530, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d4530, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d4880, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d4880, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d4ca0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d4ca0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d4f90, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d4f90, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d5260, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d5260, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d5580, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d5580, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d6470, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d6470, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d67b0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d67b0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d6ac0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d6ac0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d6d40, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d6d40, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d72d0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d72d0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d7800, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d7800, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d7bc0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d7bc0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d7ef0, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d7ef0, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d8190, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d8190, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d8460, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d8460, nfs::audio::RegisterUnderMutex);
NFS_BIND_CODE(0x004d8710, nfs::audio::RegisterUnderMutex);
NFS_DIAGNOSTIC_CODE(0x004d8710, nfs::audio::RegisterUnderMutex);
