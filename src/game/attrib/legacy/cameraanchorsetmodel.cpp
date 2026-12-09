#include <stdarg.h>
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/string/string.h"
#include "game/attrib/legacy/cameraanchor.h"
#include "core/original_data/shared/objects.h"

// CameraAnchor_SetModel, zCamera.obj.

namespace nfs::car {
void* FindStage_739940(void* key);
}  // namespace nfs::car

namespace nfs::sweep06 {

namespace {
inline unsigned char* Bytes(void* self, unsigned offset) {
    return static_cast<unsigned char*>(self) + offset;
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using FindStage_739940Fn = decltype(::nfs::car::FindStage_739940);

// 0x00471370, thiscall, one stack argument (a key), `ret 0x4`: no-op if the
// key already matches the cached one at +0x90. Otherwise it looks the key
// up (0x00739940, restored as nfs::car::FindStage_739940), falls back to
// the fixed record at 0x00890978 if that misses, hashes the record's own
// text (0x004549B0, restored as nfs::HashStringLower) and resolves it
// against a fixed class hash (0xA5B543B7) through
// nfs::attrib::FindCollectionOrDefault, then installs the result into the
// CollectionHandle embedded at +0xEC.
void NFS_THISCALL CameraAnchor_SetModel(void* self, unsigned key) {
    auto* const cameraanchor = static_cast<::nfs::attrib::CameraAnchor*>(self);
    unsigned& cached_key = cameraanchor->field_90;
    if (cached_key == key) {
        return;
    }

    void* record = ::nfs::Named<FindStage_739940Fn>(&::nfs::car::FindStage_739940)(
        reinterpret_cast<void*>(key));
    if (record == nullptr) {
        record = reinterpret_cast<void*>(NFS_AT(sharedZeroSentinel));
    }
    cached_key = key;

    const unsigned collection_key =
        nfs::HashStringLower(reinterpret_cast<const char*>(record));
    nfs::attrib::Collection* const collection =
        nfs::attrib::FindCollectionOrDefault(0xa5b543b7u, collection_key);
    nfs::attrib::HandleSetCollection(
        reinterpret_cast<nfs::attrib::CollectionHandle*>(Bytes(self, 0xec)),
        collection);
}

}  // namespace nfs::sweep06

NFS_BIND_CODE(0x00471370, nfs::sweep06::CameraAnchor_SetModel);
NFS_DIAGNOSTIC_CODE(0x00471370, nfs::sweep06::CameraAnchor_SetModel);
