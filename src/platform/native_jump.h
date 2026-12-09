#pragma once

#include "core/original.h"

#include <cstddef>
#include <cstdint>

namespace nfs::platform {

// Layout of the x86 context held in a protected Lua call's stack record.
struct NativeJumpContext {
    std::uintptr_t framePointer;
    std::uintptr_t savedEbx;
    std::uintptr_t savedEdi;
    std::uintptr_t savedEsi;
    std::uintptr_t stackPointer;
    const void* resumeAddress;
    void* registration;
    int scope;
    unsigned cookie;
    void (NFS_STDCALL *unwind)(NativeJumpContext*);
    unsigned unwindData[6];
};

static_assert(sizeof(NativeJumpContext) == 0x40);
static_assert(offsetof(NativeJumpContext, stackPointer) == 0x10);
static_assert(offsetof(NativeJumpContext, resumeAddress) == 0x14);
static_assert(offsetof(NativeJumpContext, registration) == 0x18);
static_assert(offsetof(NativeJumpContext, scope) == 0x1c);
static_assert(offsetof(NativeJumpContext, cookie) == 0x20);
static_assert(offsetof(NativeJumpContext, unwind) == 0x24);
static_assert(offsetof(NativeJumpContext, unwindData) == 0x28);

// Only the zero unwind-argument form is used. Keep the reserved stack
// word so the restored stack and resume address match the protected caller.
[[gnu::returns_twice]] int CaptureJumpContext(NativeJumpContext* context, int reserved);
[[noreturn]] void ResumeJumpContext(NativeJumpContext* context, int value);

}  // namespace nfs::platform
