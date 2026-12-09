#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/field.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL ListClear_705390(void* self);
}  // namespace nfs::stl



namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
// 0x005D0370, FastMem::Free on the pool at 0x00925B30: thiscall,
// `ret 0xc`.
void PoolFree(void* block, unsigned size) {
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                       block, size, nullptr);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070F800, 202 bytes. thiscall, bare `ret`; called from 0x00710130. The
// vtable 0x008B259C goes in and the list at +0x14 is cleared (0x00705390);
// the Hermes handlers at +0x90, +0x98, +0x94 and +0x9C, in that order, are
// destroyed (0x00664CC0, cdecl) where present. Then the base: +0x10 gets
// 0x008967FC, the list is cleared again, its 0x18-byte head (+0x18) goes
// back to the pool and the word is cleared, and 0x008B1E98 goes in. The
// original's unwind frame covers the member; nothing here throws.
void NFS_THISCALL Destroy_70f800(void* self) {
    using ClearFn = void NFS_THISCALL(void* self);
    unsigned char* const base = static_cast<unsigned char*>(self);
    const auto destroy = [base](unsigned offset) {
        using DestroyFn = void(unsigned handler);
        void* const handler = At<void*>(base, offset);
        if (handler != nullptr) {
            ::nfs::message::Unsubscribe(
                reinterpret_cast<unsigned>(handler));
        }
    };
    At<unsigned>(base, 0x0) = NFS_AT(rdata_008B2598, 0x4);
    ::nfs::Named<ClearFn>(&::nfs::stl::ListClear_705390)(base + 0x14);
    destroy(0x90u);
    destroy(0x98u);
    destroy(0x94u);
    destroy(0x9cu);
    At<unsigned>(base, 0x10) = NFS_AT(soundObjectBaseDispatch);
    ::nfs::Named<ClearFn>(&::nfs::stl::ListClear_705390)(base + 0x14);
    void* const head = At<void*>(base, 0x18);
    if (head != nullptr) {
        PoolFree(head, 0x18u);
    }
    At<void*>(base, 0x18) = nullptr;
    At<unsigned>(base, 0x0) = NFS_AT(rdata_008B1D98, 0x100);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070f800, nfs::audio::Destroy_70f800);
NFS_DIAGNOSTIC_CODE(0x0070f800, nfs::audio::Destroy_70f800);

NFS_BIND_CODE(0x00710130,
    nfs::memory::DeleteOwnedStorage<0x00710130, &nfs::audio::Destroy_70f800>);
NFS_DIAGNOSTIC_CODE(0x00710130,
    nfs::memory::DeleteOwnedStorage<0x00710130, &nfs::audio::Destroy_70f800>);
