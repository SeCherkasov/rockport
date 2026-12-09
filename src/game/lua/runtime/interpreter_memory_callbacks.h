#pragma once

#include "core/original.h"
#include "game/lua/original_data/objects.h"

// The ABI kernels use the same live cells as the C++ accessors.
#define NFS_LUA_RESIZE_SLOT_ASM NFS_ASM_AT(lua_interpreter_resize_callback, +0x0, 0x0091e0e0)
#define NFS_LUA_RELEASE_SLOT_ASM NFS_ASM_AT(lua_interpreter_release_callback, +0x0, 0x0091e0e4)

namespace nfs::lua {
struct ValueStack;

class InterpreterMemoryCallbacks {
public:
    using Resize = void*(ValueStack*, void*, unsigned, unsigned, int);
    using Release = void(ValueStack*, void*, unsigned, int);

    static Resize* CurrentResize() { return ResizeSlot(); }
    static Release* CurrentRelease() { return ReleaseSlot(); }

    static void InstallRuntimeDefaults() {
        ResizeSlot() = &ResizeDefault;
        ReleaseSlot() = &ReleaseDefault;
    }

    // The setter returns the resize pointer in EAX, including for null input.
    static Resize* Replace(Resize* resize, Release* release);

    // A few native entries propagate the release callback's raw EAX.
    static unsigned ReleaseKeepingResult(ValueStack*, void*, unsigned, int)
        __attribute__((naked, noipa));

    // Native ABI entries installed by the runtime constructor.
    static void* ResizeDefault(ValueStack*, void*, unsigned, unsigned, int)
        __attribute__((naked, noipa));
    static void ReleaseDefault(ValueStack*, void*, unsigned, int)
        __attribute__((naked, noipa));

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static Resize* volatile resizeCallback __asm__("lua_interpreter_resize_callback");
    static Release* volatile releaseCallback __asm__("lua_interpreter_release_callback");
#endif

    static Resize* volatile& ResizeSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return resizeCallback;
#else
        return *reinterpret_cast<Resize* volatile*>(0x0091e0e0u);
#endif
    }
    static Release* volatile& ReleaseSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return releaseCallback;
#else
        return *reinterpret_cast<Release* volatile*>(0x0091e0e4u);
#endif
    }
};
}  // namespace nfs::lua
