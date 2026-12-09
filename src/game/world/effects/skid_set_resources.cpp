#include "game/world/original_data/scenery_effect_slots.h"
#include "game/world/effects/skid_set_definition.h"
#include "game/world/effects/skid_set.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}  // namespace nfs::memory
namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::render { void* GetTextureInfo_503400(unsigned key, int warn, int unloaded); }

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x004662E0 bNewSlotPool: cdecl, size, count, name, flags.
using OpenPool722290Fn = void*(unsigned size, unsigned count,
                               const char* name, unsigned flags);
// 0x00460BF0 bStringHash and 0x00503400 GetTextureInfo, both cdecl.
using Hash722290Fn = unsigned(const char* text);
using TextureInfo722290Fn = void*(unsigned hash, int first, int second);

}  // namespace

// 0x00722290, 121 bytes. InitSkids (name from zTrack.obj). The slot pool
// at 0x009A39F4 is opened once, 0x110-byte slots, the argument's count,
// named "SkidSetSlotPool" (0x008B2A18), with bit 0 of its +0x14 cleared.
// Then the 29 words 0x009942D8..0x0099434C are each cleared and set to
// GetTextureInfo(bStringHash("SKID_ROAD"), 1, 0), and 0x009A39F8 and
// 0x009A39FC are zeroed. cdecl, bare `ret`.
__attribute__((force_align_arg_pointer))
void SkidSet::InitializeResources(unsigned count) {
    if (NFS_OBJ(skidSetPool) == nullptr) {
        auto* const pool = static_cast<memory::SlotPool*>(
            ::nfs::Named<OpenPool722290Fn>(&memory::OpenNamedPool_4662e0)(
                0x110u, count, reinterpret_cast<const char*>(NFS_AT(rdata_008B2A18)), 0u));
        NFS_OBJ(skidSetPool) = pool;
        pool->objects.flags &= ~1u;
    }
    void** const textures = ::nfs::OpaqueAt<void*>(NFS_AT(bss_009942D8));
    for (unsigned i = 0; i < 29u; ++i) {
        textures[i] = nullptr;
        const unsigned hash = ::nfs::Named<Hash722290Fn>(&::nfs::str::Hash)(
            reinterpret_cast<const char*>(NFS_AT(skidSegmentEncodingAndPoolName, 0x4)));
        textures[i] =
            ::nfs::Named<TextureInfo722290Fn>(&::nfs::render::GetTextureInfo_503400)(hash, 1, 0);
    }
    NFS_OBJ(bss_009A39F8) = 0;
    NFS_OBJ(bss_009A39FC) = 0;
}

// 0x00722310. The pool at 0x009A39F4 handed back and the twenty-nine words
// from 0x009942D8 to 0x00994348 cleared. The stores are written out one by
// one: spelled as a loop the run becomes a call to memset the original does
// not make. Neither caller reads what the original leaves in eax.
__attribute__((force_align_arg_pointer))
void SkidSet::ShutdownResources() {
    auto* const pool = NFS_OBJ(skidSetPool);
    if (pool != nullptr) {
        ::nfs::memory::SlotPoolManager::DestroyCurrent(pool);
        NFS_OBJ(skidSetPool) = nullptr;
    }
    NFS_OBJ(bss_009942D8, [0]) = 0;
    NFS_OBJ(bss_009942D8, [1]) = 0;
    NFS_OBJ(bss_009942D8, [2]) = 0;
    NFS_OBJ(bss_009942D8, [3]) = 0;
    NFS_OBJ(bss_009942D8, [4]) = 0;
    NFS_OBJ(bss_009942D8, [5]) = 0;
    NFS_OBJ(bss_009942D8, [6]) = 0;
    NFS_OBJ(bss_009942D8, [7]) = 0;
    NFS_OBJ(bss_009942D8, [8]) = 0;
    NFS_OBJ(bss_009942D8, [9]) = 0;
    NFS_OBJ(bss_009942D8, [10]) = 0;
    NFS_OBJ(bss_009942D8, [11]) = 0;
    NFS_OBJ(bss_009942D8, [12]) = 0;
    NFS_OBJ(bss_009942D8, [13]) = 0;
    NFS_OBJ(bss_009942D8, [14]) = 0;
    NFS_OBJ(bss_009942D8, [15]) = 0;
    NFS_OBJ(bss_009942D8, [16]) = 0;
    NFS_OBJ(bss_009942D8, [17]) = 0;
    NFS_OBJ(bss_009942D8, [18]) = 0;
    NFS_OBJ(bss_009942D8, [19]) = 0;
    NFS_OBJ(bss_009942D8, [20]) = 0;
    NFS_OBJ(bss_009942D8, [21]) = 0;
    NFS_OBJ(bss_009942D8, [22]) = 0;
    NFS_OBJ(bss_009942D8, [23]) = 0;
    NFS_OBJ(bss_009942D8, [24]) = 0;
    NFS_OBJ(bss_009942D8, [25]) = 0;
    NFS_OBJ(bss_009942D8, [26]) = 0;
    NFS_OBJ(bss_009942D8, [27]) = 0;
    NFS_OBJ(bss_009942D8, [28]) = 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00722290, nfs::world::SkidSet::InitializeResources);
NFS_DIAGNOSTIC_CODE(0x00722290, nfs::world::SkidSet::InitializeResources);
NFS_BIND_CODE(0x00722310, nfs::world::SkidSet::ShutdownResources);
NFS_DIAGNOSTIC_CODE(0x00722310, nfs::world::SkidSet::ShutdownResources);
