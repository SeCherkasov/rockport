#include "game/memory/runtime_memory.h"
#include "game/render/geometry/frame_arena_storage.h"
#include "game/render/geometry/frame_arena.h"
#include "game/render/lighting/light_context.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
}

void FrameArena::Open(unsigned totalBytes) {
    OpenBanks((totalBytes >> 1) & 0x7ffffff0u);
}

void FrameArena::OpenBanks(unsigned bytesPerBank) {
    Global<void*>(NFS_AT(bss_00915128)) =
        ::nfs::memory::runtime::Allocate(bytesPerBank);
    Global<void*>(NFS_AT(bss_0091512C)) =
        ::nfs::memory::runtime::Allocate(bytesPerBank);
    const unsigned base = Global<unsigned>(NFS_AT(bss_00915128));
    Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = base;
    NFS_OBJ(bss_00915F7C) = bytesPerBank;
    Global<unsigned>(::nfs::render::FrameArenaLimitAddress()) = base + bytesPerBank;
    NFS_OBJ(bss_00915F90) = 0;
}

void FrameArena::ReleaseBanks() {
    ::nfs::memory::runtime::Release(
        Global<void*>(NFS_AT(bss_00915128)));
    ::nfs::memory::runtime::Release(
        Global<void*>(NFS_AT(bss_0091512C)));
    Global<unsigned>(NFS_AT(bss_00915128)) = 0;
    Global<unsigned>(NFS_AT(bss_0091512C)) = 0;
    NFS_OBJ(bss_00915F7C) = 0;
    Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = 0;
    Global<unsigned>(::nfs::render::FrameArenaLimitAddress()) = 0;
    NFS_OBJ(bss_00915F90) = 0;
}

void* FrameArena::AllocateBytes(unsigned bytes) {
    const unsigned rounded = (bytes + 15u) & 0xfffffff0u;
    const unsigned cursor = Global<unsigned>(::nfs::render::FrameArenaCursorAddress());
    const unsigned next = cursor + rounded;
    // Equality is exhausted; all arithmetic intentionally wraps at 32 bits.
    if (next < Global<unsigned>(::nfs::render::FrameArenaLimitAddress())) {
        Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = next;
        return reinterpret_cast<void*>(cursor);
    }
    const unsigned missed = Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) + rounded;
    Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) = 1;
    Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) = missed;
    return nullptr;
}

void* FrameArena::AllocateMatrices(unsigned count) {
    return AllocateBytes(count << 6);
}

LightContext* FrameArena::AllocateViewContext() {
    const unsigned cursor = Global<unsigned>(::nfs::render::FrameArenaCursorAddress());
    const unsigned limit = Global<unsigned>(::nfs::render::FrameArenaLimitAddress());
    const unsigned next = cursor + sizeof(LightContext);
    if (next < limit) {
        Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = next;
        return reinterpret_cast<LightContext*>(cursor);
    }
    // This inline-allocation contract publishes the counter before the flag.
    Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) = Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) + sizeof(LightContext);
    Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) = 1;
    return nullptr;
}

void FrameArena::Swap() {
    if (Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) != 0) {
        const unsigned running = Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress());
        if (running > NFS_OBJ(bss_00915F9C)) {
            NFS_OBJ(bss_00915F9C) = running;
        }
    }
    const unsigned previous_start = Global<unsigned>(NFS_AT(bss_00915128));
    const unsigned previous_end = Global<unsigned>(NFS_AT(bss_0091512C));
    const int span =
        static_cast<int>(Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) - previous_start);
    Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) = 0;
    Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) = 0;
    if (span > static_cast<int>(NFS_OBJ(bss_00915FA0))) {
        NFS_OBJ(bss_00915FA0) = static_cast<unsigned>(span);
    }
    const unsigned prior_span = NFS_OBJ(bss_00915120);
    NFS_OBJ(bss_00915FA4) = static_cast<unsigned>(span);
    NFS_OBJ(bss_00915120) = static_cast<unsigned>(span);
    NFS_OBJ(bss_00915124) = prior_span;
    Global<unsigned>(NFS_AT(bss_00915128)) = previous_end;
    Global<unsigned>(NFS_AT(bss_0091512C)) = previous_start;
    NFS_OBJ(bss_00915F80) = previous_end;
    Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = previous_end;
    Global<unsigned>(::nfs::render::FrameArenaLimitAddress()) =
        NFS_OBJ(bss_00915F7C) + previous_end;
    NFS_OBJ(bss_00915F90) = 0;
}

// Address registrations retain the original cdecl entry contracts.
void OpenBankPair_4facf0(unsigned total) { FrameArena::Open(total); }
void ReleaseTables_4fad40() { FrameArena::ReleaseBanks(); }
void eSwapFrameMallocBuffers() { FrameArena::Swap(); }
}  // namespace nfs::render
namespace nfs::world {
void* TakeAlignedBlock(unsigned bytes) { return render::FrameArena::AllocateBytes(bytes); }
void* Allocate_405ed0(unsigned count) { return render::FrameArena::AllocateMatrices(count); }
}
NFS_BIND_CODE(0x004facf0, nfs::render::OpenBankPair_4facf0);
NFS_DIAGNOSTIC_CODE(0x004facf0, nfs::render::OpenBankPair_4facf0);
NFS_BIND_CODE(0x004fad40, nfs::render::ReleaseTables_4fad40);
NFS_DIAGNOSTIC_CODE(0x004fad40, nfs::render::ReleaseTables_4fad40);
NFS_BIND_CODE(0x004fad80, nfs::render::eSwapFrameMallocBuffers);
NFS_DIAGNOSTIC_CODE(0x004fad80, nfs::render::eSwapFrameMallocBuffers);
NFS_BIND_CODE(0x00405e80, nfs::world::TakeAlignedBlock);
NFS_DIAGNOSTIC_CODE(0x00405e80, nfs::world::TakeAlignedBlock);
NFS_BIND_CODE(0x00405ed0, nfs::world::Allocate_405ed0);
NFS_DIAGNOSTIC_CODE(0x00405ed0, nfs::world::Allocate_405ed0);
