#include "game/render/device/render_state.h"
#include "game/render/scene/frame_counters.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::sweep12 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

// 0x006C6770, cdecl. Eight stack words filed straight into eight
// consecutive globals starting at 0x00987B34 -- no branch, no call.
void DrawXenonEmitters(unsigned a0, unsigned a1, unsigned a2, unsigned a3,
                            unsigned a4, unsigned a5, unsigned a6,
                            unsigned a7) {
    auto& arguments = ::nfs::render::FrameCounters::Current().xenonArguments;
    arguments[0] = a0;
    arguments[1] = a1;
    arguments[2] = a2;
    arguments[3] = a3;
    arguments[4] = a4;
    arguments[5] = a5;
    arguments[6] = a6;
    arguments[7] = a7;
}
namespace {

// 0x006C6CC0, cdecl, **two** stack arguments. Guards a per-key cache: if `key`
// still matches ds:0x982CB4 and ds:0x982CC8 still matches ds:0x982C80, the
// cached answer stands and the call returns `key` unchanged; otherwise it
// clears the four dependent words at ds:0x982CB8..0x982CC4, restamps the two
// keys, bumps the counter at ds:0x987B30, and tail-jumps into the rebuild at
// 0x006C68B0 (src/game/frontend/screens/screenpassstate.cpp).
//
// The second argument is not this body's: the tail jump at 0x006C6D09 leaves
// the whole incoming frame in place, and 0x006C68B0 reads a second word from
// it (`mov eax,DWORD PTR [ebp+0xc]` at 0x006C6A7D, taken for one bit). Every
// caller in the image pushes it -- `push 0x0; push key` at 0x006C1139,
// 0x006CEF0F, 0x006D1661 and the rest -- so it is an argument of this
// function, forwarded, and not a word read past the frame. Declared with one
// argument the forwarding call handed the rebuild whatever lay beyond, which
// no check can see: `ret` is bare on both sides and cdecl says nothing.

using RebuildFn = unsigned(unsigned key, unsigned flags);

}  // namespace

unsigned ValidateAndDispatch_c6cc0(unsigned key, unsigned flags) {
    auto& cache = ::nfs::render::RenderState::BindingCache();
    void* const pass = reinterpret_cast<void*>(key);
    const bool samePass = cache.primaryPass == pass;
    // 006C6CCA captures the host once, even if the first comparison failed.
    void* const shaderHost = Global<void* volatile>(NFS_AT(bss_00982C80));
    if (!samePass || cache.shaderHost != shaderHost) {
        ++::nfs::render::FrameCounters::Current().bindingCacheMisses;
        cache.primaryPass = pass;
        cache.secondInput = nullptr;
        cache.thirdInput = nullptr;
        cache.fourthInput = nullptr;
        cache.fifthInput = nullptr;
        cache.shaderHost = shaderHost;
        return ::nfs::CodeAt<RebuildFn>(0x006c68b0u)(key, flags);
    }
    return key;
}

// 0x006C6ED0, cdecl, no arguments. Bumps one counter.
void IncrementCounter_c6ed0() { ++::nfs::render::FrameCounters::Current().extraCount; }

}  // namespace nfs::sweep12

NFS_BIND_CODE(0x006c6770, nfs::sweep12::DrawXenonEmitters);
NFS_DIAGNOSTIC_CODE(0x006c6770, nfs::sweep12::DrawXenonEmitters);
NFS_BIND_CODE(0x006c6cc0, nfs::sweep12::ValidateAndDispatch_c6cc0);
NFS_DIAGNOSTIC_CODE(0x006c6cc0, nfs::sweep12::ValidateAndDispatch_c6cc0);
NFS_BIND_CODE(0x006c6ed0, nfs::sweep12::IncrementCounter_c6ed0);
NFS_DIAGNOSTIC_CODE(0x006c6ed0, nfs::sweep12::IncrementCounter_c6ed0);
