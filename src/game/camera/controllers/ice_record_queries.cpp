#include "game/camera/controllers/ice_manager.h"
#include "core/hook.h"

namespace nfs::camera {
namespace {
ICERecord* RecordAt(ICERecord* base, unsigned index) {
    return reinterpret_cast<ICERecord*>(reinterpret_cast<unsigned>(base) + index * 20u);
}
}

ICERecord* ICERecordRange::Find(unsigned key) const {
    auto* scan = data;
    for (int left = count; left > 0; --left) {
        if (scan->key == key) return scan;
        scan = RecordAt(scan, 1);
    }
    return nullptr;
}

unsigned ICERecordRange::CountLinked() const {
    unsigned total = 0;
    auto* scan = data;
    for (int left = count; left > 0; --left) {
        if (scan->linkedCount != 0) ++total;
        scan = RecordAt(scan, 1);
    }
    return total;
}

// The kind-dispatched native entries read the data pointer before the count,
// even for an empty array. Keep those volatile reads in separate statements.
ICERecordRange ICEManager::Records(unsigned kind) {
    ICERecord* data;
    int count;
    switch (kind) {
    case 0: data = groupRecords; count = groupCount; break;
    case 1: data = kind1Records; count = kind1Count; break;
    case 2: data = fallbackRecords; count = fallbackCount; break;
    case 3: data = playbackRecords; count = playbackCount; break;
    default: return {nullptr, 0};
    }
    return {data, count};
}

ICERecord* ICEManager::FindRecord(unsigned kind, unsigned key) {
    return Records(kind).Find(key);
}

// The four fixed-kind entries test count before touching their data pointer.
ICERecord* ICEManager::FindRecordInKind(unsigned kind, unsigned key) {
    int count;
    switch (kind) {
    case 0: count = groupCount; break;
    case 1: count = kind1Count; break;
    case 2: count = fallbackCount; break;
    case 3: count = playbackCount; break;
    default: return nullptr;
    }
    if (count <= 0) return nullptr;
    ICERecord* data;
    switch (kind) {
    case 0: data = groupRecords; break;
    case 1: data = kind1Records; break;
    case 2: data = fallbackRecords; break;
    default: data = playbackRecords; break;
    }
    return ICERecordRange{data, count}.Find(key);
}

unsigned ICEManager::CountLinkedRecords(unsigned kind) {
    return Records(kind).CountLinked();
}

ICERecord* ICEManager::CurrentRecord() {
    const unsigned kind = selectedRecordKind;
    const int index = selectedRecordIndex;
    if (kind > 3) return nullptr;
    int count;
    switch (kind) {
    case 0: count = groupCount; break;
    case 1: count = kind1Count; break;
    case 2: count = fallbackCount; break;
    default: count = playbackCount; break;
    }
    // Native DEC wraps before the signed clamp; INT_MIN is not an overflow
    // in this unsigned transport of the count's raw word.
    const int last = __builtin_bit_cast(int, static_cast<unsigned>(count) - 1u);
    int clamped = index > 0 ? index : 0;
    if (last < clamped) clamped = last;
    if (clamped != index) return nullptr;
    ICERecord* data;
    switch (kind) {
    case 0: data = groupRecords; break;
    case 1: data = kind1Records; break;
    case 2: data = fallbackRecords; break;
    default: data = playbackRecords; break;
    }
    return RecordAt(data, static_cast<unsigned>(index));
}

unsigned ICEManager::FindGroupPayload(unsigned key) {
    auto* record = FindRecordInKind(0, key);
    return record != nullptr ? record->linkedCount : 0u;
}

// Fixed native fronts retain thiscall cleanup and full raw pointer results.
ICERecord* NFS_THISCALL FindGroupRecord(ICEManager* self, unsigned key) {
    return self->FindRecordInKind(0, key);
}
ICERecord* NFS_THISCALL FindKind1Record(ICEManager* self, unsigned key) {
    return self->FindRecordInKind(1, key);
}
ICERecord* NFS_THISCALL FindFallbackRecord(ICEManager* self, unsigned key) {
    return self->FindRecordInKind(2, key);
}
ICERecord* NFS_THISCALL FindPlaybackRecord(ICEManager* self, unsigned key) {
    return self->FindRecordInKind(3, key);
}
ICERecord* NFS_THISCALL FindCameraRecord(ICEManager* self, unsigned kind, unsigned key) {
    return self->FindRecord(kind, key);
}
unsigned NFS_THISCALL CountLinkedCameraRecords(ICEManager* self, unsigned kind) {
    return self->CountLinkedRecords(kind);
}
ICERecord* NFS_THISCALL CurrentCameraRecord(ICEManager* self) {
    return self->CurrentRecord();
}
void* NFS_THISCALL FindCameraGroupPayload(ICEManager* self, unsigned key) {
    return reinterpret_cast<void*>(self->FindGroupPayload(key));
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046E310, nfs::camera::FindGroupRecord);
NFS_DIAGNOSTIC_CODE(0x0046E310, nfs::camera::FindGroupRecord);
NFS_BIND_CODE(0x0046E350, nfs::camera::FindKind1Record);
NFS_DIAGNOSTIC_CODE(0x0046E350, nfs::camera::FindKind1Record);
NFS_BIND_CODE(0x0046E390, nfs::camera::FindFallbackRecord);
NFS_DIAGNOSTIC_CODE(0x0046E390, nfs::camera::FindFallbackRecord);
NFS_BIND_CODE(0x0046E3D0, nfs::camera::FindPlaybackRecord);
NFS_DIAGNOSTIC_CODE(0x0046E3D0, nfs::camera::FindPlaybackRecord);
NFS_BIND_CODE(0x0046E410, nfs::camera::CurrentCameraRecord);
NFS_DIAGNOSTIC_CODE(0x0046E410, nfs::camera::CurrentCameraRecord);
NFS_BIND_CODE(0x0046E690, nfs::camera::CountLinkedCameraRecords);
NFS_DIAGNOSTIC_CODE(0x0046E690, nfs::camera::CountLinkedCameraRecords);
NFS_BIND_CODE(0x0046E710, nfs::camera::FindCameraGroupPayload);
NFS_DIAGNOSTIC_CODE(0x0046E710, nfs::camera::FindCameraGroupPayload);
NFS_BIND_CODE(0x0046E760, nfs::camera::FindCameraRecord);
NFS_DIAGNOSTIC_CODE(0x0046E760, nfs::camera::FindCameraRecord);
