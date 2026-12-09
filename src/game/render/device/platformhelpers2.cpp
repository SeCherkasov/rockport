#include "platform/render/materials.h"
#include "game/render/device/render_state.h"
#include "game/render/scene/frame_counters.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend

// Sub, zPlatform.obj.

// 0x006C6D10 -- cdecl, two stack words, bare `ret`. Both callers (0x006D7660
// and 0x006E0200) hand it a five-word record taken from inside their own
// object (`lea ecx,[esi+0x24]`) and one more word, and neither reads eax
// afterwards, so the body answers nothing.
//
// The cache stores five record words, the shader host, and the pass flags.
// When the six compared words still match, the body does nothing. The fifth
// record word (0x00982CC4) is written but not checked. The guard compares
// 0x00982CB4, 0x00982CB8, 0x00982CBC, 0x00982CC0, 0x00982CC8 and 0x00982CD0
// and stops at the first difference.
//
// When something did change, the counter at 0x00987B30 goes up by one, the five
// record words are refreshed, and four of them are resolved two links
// deep -- the word itself, its own first word, and +0x18 of that -- with a
// null at either link answering nothing. The fifth word is refreshed and
// resolved one link deep into a local the original never reads again; that
// dead load is not written out here.
//
// The first of the four resolutions is also the gate: when it comes out empty
// the body stops there, leaving 0x00982CC8 and 0x00982CD0 as they were and
// making no calls. Otherwise those two are published, 0x006C68B0 is called
// with the first word and the flags, and the remaining three resolutions are
// each handed to slot 0xD0 of the device table of the host at 0x00982C80 --
// the same three-word stdcall shape src/game/render/legacy/sub.cpp uses, with
// the device itself as the first word. Each of the three re-reads the host
// global, which is what the original does (`mov eax,ds:0x982c80` after every
// call).

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Slot 0xD0 of the device's own table: nothing is cleaned up after the three
// pushes, so the callee takes them, and the device travels as the first of
// them rather than in ecx.

// 0x006C68B0 -- cdecl, two stack words; the caller cleans them (`add esp,8`).
using ApplyFn = void(void* first, unsigned flags);

constexpr auto kHost = NFS_DATA_LOCATION(bss_00982C80);       // the host object

// The word, its own first word, and +0x18 of that; nothing when either link
// is missing.
void* Resolve(void* word) {
    if (word == nullptr) {
        return nullptr;
    }
    void* const inner = At<void*>(word, 0x00);
    if (inner == nullptr) {
        return nullptr;
    }
    return At<void*>(inner, 0x18);
}

// One of the three tail publications. The order of the two tests is the
// original's: a missing source leaves the host untouched and nothing is read
// from it, and a missing target stops short of the call. `host` is carried in
// and out rather than re-read here because the original re-reads the global
// only after a call it actually made -- an empty source or an empty target
// leaves the register holding the value read after the previous call.
void Publish(void*& host, void* source, int offset) {
    if (source == nullptr) {
        return;
    }
    void* const target = At<void*>(At<void*>(host, 0x44), offset);
    if (target == nullptr) {
        return;
    }
    void* const device = At<void*>(host, 0x48);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(target),
                                                            source);
    host = Global<void*>(NFS_LOCATION_ADDRESS(kHost));
}

}  // namespace

void Sub_6c6d10(void* record, unsigned flags) {
    auto& cache = RenderState::BindingCache();
    if (cache.primaryPass == At<void*>(record, 0x00) &&
        cache.secondInput == At<void*>(record, 0x04) &&
        cache.thirdInput == At<void*>(record, 0x08) &&
        cache.fourthInput == At<void*>(record, 0x0c) &&
        cache.shaderHost == Global<void*>(NFS_LOCATION_ADDRESS(kHost)) &&
        RenderState::BindingFlags() == flags) {
        return;
    }

    ++FrameCounters::Current().bindingCacheMisses;

    cache.primaryPass = At<void*>(record, 0x00);
    void* const first = Resolve(At<void*>(record, 0x00));

    cache.secondInput = At<void*>(record, 0x04);
    void* const second = Resolve(At<void*>(record, 0x04));

    cache.thirdInput = At<void*>(record, 0x08);
    void* const third = Resolve(At<void*>(record, 0x08));

    cache.fourthInput = At<void*>(record, 0x0c);
    void* const fourth = Resolve(At<void*>(record, 0x0c));

    cache.fifthInput = At<void*>(record, 0x10);

    if (first == nullptr) {
        return;
    }

    cache.shaderHost = Global<void*>(NFS_LOCATION_ADDRESS(kHost));
    RenderState::BindingFlags() = flags;
    ::nfs::CodeAt<ApplyFn>(0x006c68b0u)(At<void*>(record, 0x00), flags);

    void* host = Global<void*>(NFS_LOCATION_ADDRESS(kHost));
    Publish(host, second, 0x9ac);
    Publish(host, third, 0x844);
    Publish(host, fourth, 0xca4);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c6d10, nfs::render::Sub_6c6d10);
NFS_DIAGNOSTIC_CODE(0x006c6d10, nfs::render::Sub_6c6d10);
