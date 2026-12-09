#include "game/attrib/vehicle/normalised_span_registry.h"
#include "game/car/original_data/vehicle_registry_storage.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using PredicateFn = bool(void* handle);
}  // namespace

bool NormalisedSpanRegistry::SelectCollectionKey(void* handle, unsigned& key) {
    if (!::nfs::CodeAt<PredicateFn>(0x0066c9a0u)(handle)) {
        return false;
    }

    CollectionHandle* const self =
        static_cast<CollectionHandle*>(handle);
    key = HandleGetCollectionKey(self);
    if ((static_cast<unsigned char>(self->flags) & 1) != 0) {
        key = HandleGetParentCollectionKey(self);
    }

    return true;
}

bool NormalisedSpanRegistry::CopyRecordWords(
    unsigned key, unsigned* out, unsigned offset) {
    void* const head = *reinterpret_cast<void**>(NFS_AT_INT(
        vehicleOverlapRegistry, offsetof(::nfs::containers::NodeList, head)));
    void* node = At<void*>(head, 0x0);
    while (node != head) {
        if (At<unsigned>(node, 0x2c) == key) {
            const unsigned* const source =
                &At<unsigned>(node, offset);
            out[0] = source[0];
            out[1] = source[1];
            out[2] = source[2];
            return true;
        }
        node = At<void*>(node, 0x0);
    }
    return false;
}

bool NormalisedSpanRegistry::ReadLowerWords(void* handle, unsigned* out) {
    unsigned key;
    if (!SelectCollectionKey(handle, key)) {
        return false;
    }
    return CopyRecordWords(key, out, 0x14);
}

bool NormalisedSpanRegistry::ReadUpperWords(void* handle, unsigned* out) {
    unsigned key;
    if (!SelectCollectionKey(handle, key)) {
        return false;
    }
    return CopyRecordWords(key, out, 0x20);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00679660, nfs::attrib::NormalisedSpanRegistry::ReadLowerWords);
NFS_DIAGNOSTIC_CODE(0x00679660, nfs::attrib::NormalisedSpanRegistry::ReadLowerWords);
NFS_BIND_CODE(0x006796c0, nfs::attrib::NormalisedSpanRegistry::ReadUpperWords);
NFS_DIAGNOSTIC_CODE(0x006796c0, nfs::attrib::NormalisedSpanRegistry::ReadUpperWords);
