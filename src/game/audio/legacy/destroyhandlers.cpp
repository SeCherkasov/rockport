#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// DestroyHandlers, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// The destructors of the speech objects: `Table` goes in, the `Count`
// message handlers from `First` on are destroyed in order when present
// (Hermes::Handler::Destroy, 0x00664CC0, cdecl), and the base table
// 0x008B1E98 goes in. Thiscall, bare `ret`. The SEH frame of the original
// is not reproduced; nothing here throws.
//   0x00700840, 113 bytes: 0x008B1EE0, three from +0x3C;
//   0x00700AD0, 113 bytes: 0x008B1F28, three from +0x34;
//   0x00700CD0, 145 bytes: 0x008B1F4C, five from +0x50.
template <auto Table, unsigned First, unsigned Count>
void NFS_THISCALL DestroyHandlers(void* self) {
    using DestroyFn = void(unsigned handler);
    At<unsigned>(self, 0x0) = Table.Address();
    for (unsigned index = 0; index < Count; ++index) {
        void* const handler = At<void*>(self, First + index * 4u);
        if (handler != nullptr) {
            ::nfs::message::Unsubscribe(
                reinterpret_cast<unsigned>(handler));
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008B1D98, 0x100);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00700840,
            nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x148), 0x3cu, 3u>);
NFS_DIAGNOSTIC_CODE(0x00700840,
            nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x148), 0x3cu, 3u>);
NFS_BIND_CODE(0x007047e0,
            nfs::memory::DeleteOwnedStorage<0x007047e0,
                &nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x148), 0x3cu, 3u>>);
NFS_DIAGNOSTIC_CODE(0x007047e0,
            nfs::memory::DeleteOwnedStorage<0x007047e0,
                &nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x148), 0x3cu, 3u>>);
NFS_BIND_CODE(0x00700ad0,
            nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x190), 0x34u, 3u>);
NFS_DIAGNOSTIC_CODE(0x00700ad0,
            nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x190), 0x34u, 3u>);
NFS_BIND_CODE(0x007049b0,
            nfs::memory::DeleteOwnedStorage<0x007049b0,
                &nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x190), 0x34u, 3u>>);
NFS_DIAGNOSTIC_CODE(0x007049b0,
            nfs::memory::DeleteOwnedStorage<0x007049b0,
                &nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x190), 0x34u, 3u>>);
NFS_BIND_CODE(0x00700cd0,
            nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x1b4), 0x50u, 5u>);
NFS_DIAGNOSTIC_CODE(0x00700cd0,
            nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x1b4), 0x50u, 5u>);
NFS_BIND_CODE(0x00704a00,
            nfs::memory::DeleteOwnedStorage<0x00704a00,
                &nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x1b4), 0x50u, 5u>>);
NFS_DIAGNOSTIC_CODE(0x00704a00,
            nfs::memory::DeleteOwnedStorage<0x00704a00,
                &nfs::audio::DestroyHandlers<NFS_COPY_LOCATION(rdata_008B1D98, 0x1b4), 0x50u, 5u>>);
