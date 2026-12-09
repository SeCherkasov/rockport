#include "game/memory/pools/fast_memory.h"
#include "game/world/collision/world_connection_server.h"
#include "game/world/collision/world_connection_reference.h"
#include "game/sim/connection.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/collision/wcollider.h"
#include "game/world/roads/wroadnav.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"

namespace nfs::render {
unsigned NFS_THISCALL ClearPair_4ff180(void* self);;
using ClearPair_4ff180Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void NFS_THISCALL Destroy_5094c0(void* self);
}  // namespace nfs::render
namespace nfs::sweep04 {
void NFS_THISCALL ReleaseTable_77c6e0(void* self);
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
void NFS_THISCALL WCollisionTriList_clear_all(void* self);
}  // namespace nfs::sweep13



namespace nfs::world {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* const kFastMem_7808c0 = reinterpret_cast<void*>(NFS_AT(fastMemoryPool));

// 0x005D0370 FastMem::Free: thiscall, `ret 0xc` (block, size, list).
// A thiscall body with no stack words and a bare `ret`.
using Plain7808c0Fn = void NFS_THISCALL(void* self);
// 0x004FF180 answers in eax; the named seats drop it.
using Plain4ff180Fn = unsigned NFS_THISCALL(void* self);

}  // namespace

// 0x007815F0, 128 bytes. Clears parts of a collision list by flag bits:
// 0x08 hands the word vector at +0x40 back to gFastMem (its capacity in
// bytes, `sar 2; shl 2`), zeroes the three words and clears the tri list
// at +0x5C (0x00781580); 0x04 clears the vector at +0x4C (0x0077C6E0);
// 0x10 frees and zeroes the word vector at +0x74. Thiscall, `ret 0x4`.
void NFS_THISCALL Clear_7815f0(void* self, unsigned char flags) {
    if ((flags & 0x8u) != 0u) {
        char* const first = At<char*>(self, 0x40);
        if (first != nullptr) {
            const unsigned bytes = static_cast<unsigned>(
                (static_cast<int>(At<char*>(self, 0x48) - first) >> 2) << 2);
            ::nfs::memory::FastMemFree(static_cast<::nfs::memory::FastMem*>(kFastMem_7808c0),
                                                         first, bytes, nullptr);
        }
        At<unsigned>(self, 0x40) = 0u;
        At<unsigned>(self, 0x44) = 0u;
        At<unsigned>(self, 0x48) = 0u;
        ::nfs::Named<Plain7808c0Fn>(&::nfs::sweep13::WCollisionTriList_clear_all)(
            static_cast<char*>(self) + 0x5c);
    }
    if ((flags & 0x4u) != 0u) {
        ::nfs::Named<Plain7808c0Fn>(&::nfs::sweep04::ReleaseTable_77c6e0)(
            static_cast<char*>(self) + 0x4c);
    }
    if ((flags & 0x10u) != 0u) {
        char* const first = At<char*>(self, 0x74);
        if (first != nullptr) {
            const unsigned bytes = static_cast<unsigned>(
                (static_cast<int>(At<char*>(self, 0x7c) - first) >> 2) << 2);
            ::nfs::memory::FastMemFree(static_cast<::nfs::memory::FastMem*>(kFastMem_7808c0),
                                                         first, bytes, nullptr);
        }
        At<unsigned>(self, 0x74) = 0u;
        At<unsigned>(self, 0x78) = 0u;
        At<unsigned>(self, 0x7c) = 0u;
    }
}
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace


}  // namespace nfs::world



namespace nfs::world {

namespace {

// 0x005D29D0 FastMem::Alloc: thiscall, `ret 0x8` (size, list).
// 0x0077C5B0: thiscall, `ret 0x8` -- map find(out, const key&).
using Find784ec0Fn = void NFS_THISCALL(void* map, void** out,
                                       const unsigned* key);
// 0x007835E0: thiscall, `ret 0x4` -- map operator[](const key&).
using Index784ec0Fn = void** NFS_THISCALL(void* map, const unsigned* key);


}  // namespace

// 0x00787580, 231 bytes. WCollider::Create in the reference map. A non-zero
// key already present in the map at 0x009B3A08 (head at 0x009B3A0C) with a
// live collider at +0x10 of its node only bumps that collider's count at
// +0x8C and answers it. Otherwise 0x98 bytes come from gFastMem and are
// constructed (0x00787420, the last three arguments: 0x007875F2..0x007875FB
// push E+0x10, E+0xC and E+8 -- the key is not among them), the key goes
// to +0x90, the count at +0x8C rises, and with a key the collider is stored
// at map[key] (0x00783390). A failed allocation is written through as null,
// as the original does. Cdecl with four words (0x006B5F69 pushes four),
// `ret`, the collider in eax.
void* Create_787580(unsigned key, void* second, void* third, void* fourth) {
    if (key != 0u) {
        unsigned lookup = key;
        void* found;
        ::nfs::CodeAt<Find784ec0Fn>(0x0077c500u)(
            reinterpret_cast<void*>(NFS_AT(bss_009B3A08)), &found, &lookup);
        if (found != NFS_OBJ(bss_009B3A08, .field_04)) {
            void* const held = At<void*>(found, 0x10);
            if (held != nullptr) {
                ++At<int>(held, 0x8c);
                return held;
            }
        }
    }
    void* const block = ::nfs::memory::FastMemAlloc(
        static_cast<::nfs::memory::FastMem*>(kFastMem_7808c0), 0x98u, nullptr);
    void* collider = ::nfs::Opaque<void*>(nullptr);
    if (block != nullptr) {
        collider = WCollider::Construct(
            block, second, third, fourth);
    }
    const int count = At<int>(collider, 0x8c) + 1;
    At<unsigned>(collider, 0x90) = key;
    At<int>(collider, 0x8c) = count;
    if (key != 0u) {
        *::nfs::CodeAt<Index784ec0Fn>(0x00783390u)(
            reinterpret_cast<void*>(NFS_AT(bss_009B3A08)), &key) = collider;
    }
    return collider;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007815f0, nfs::world::Clear_7815f0);
NFS_DIAGNOSTIC_CODE(0x007815f0, nfs::world::Clear_7815f0);
NFS_BIND_CODE(0x00787580, nfs::world::Create_787580);
NFS_DIAGNOSTIC_CODE(0x00787580, nfs::world::Create_787580);
