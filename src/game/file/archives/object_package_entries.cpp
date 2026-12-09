#include "game/render/resources/render_resource_fixups.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/file/archives/object_package.h"
#include "game/file/archives/solid_section_registry.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/render/resources/retirement.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/legacy/file.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// NFS_OBJ uses the translation unit's Global accessor.
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Native entry 0x00507460: cdecl (reply, request), bare ret. Preserve the
// null-request opaque store at +0x7c and callback-before-unlink order.
void ObjectPackage::Release(void* reply, void* request) {
    auto* const package = static_cast<ObjectPackageChunk*>(reply);
    if (package->id != 0x80134010u) {
        return;
    }

    auto& stats = MutableStatistics();
    unsigned char* record = package->Payload();
    unsigned char* const last = record + package->payload_bytes;
    unsigned char* transfer = nullptr;

    while (record < last) {
        const auto* const chunk = reinterpret_cast<ObjectPackageChunk*>(record);
        const unsigned tag = chunk->id;
        if (tag == static_cast<unsigned>(ObjectPackageRecord::Object)) {
            transfer = reinterpret_cast<unsigned char*>(
                (reinterpret_cast<unsigned>(record) + 0x17u) & ~0xfu);
        } else if (tag == static_cast<unsigned>(ObjectPackageRecord::Block)) {
            stats.blockPayloadBytes = stats.blockPayloadBytes - At<unsigned>(record, 0x4);
        } else if (tag == static_cast<unsigned>(ObjectPackageRecord::BlockWords)) {
            stats.blockPayloadBytes = stats.blockPayloadBytes - At<unsigned>(record, 0x4);
        } else if (tag == static_cast<unsigned>(ObjectPackageRecord::BlockTriples)) {
            stats.blockPayloadBytes = stats.blockPayloadBytes - At<unsigned>(record, 0x4);
        } else if (tag == static_cast<unsigned>(ObjectPackageRecord::ExtendedBlock)) {
            stats.extendedBlockPayloadBytes =
                stats.extendedBlockPayloadBytes - At<unsigned>(record, 0x4);
        } else if (tag == static_cast<unsigned>(ObjectPackageRecord::AlignedBlock)) {
            // Known and carried by the walk alone.
        } else if (tag == static_cast<unsigned>(ObjectPackageRecord::Geometry)) {
            render::ResourceRetirement::Current().UnloadGeometry(
                *reinterpret_cast<render::GeometryResourceHandle*>(transfer));
        }
        record = reinterpret_cast<unsigned char*>(chunk->Next());
    }

    RetireTransfer(transfer, request, reply);
}

void ObjectPackage::RetireTransfer(void* transfer, void* request, void* reply) {
    auto* const request_context = static_cast<ObjectPackageContextPrefix*>(request);
    auto& resource = *static_cast<ObjectPackageTransferPrefix*>(transfer);
    if (request != nullptr) {
        void* const bind_owner = request_context->bind_owner;
        void* const bind_slots = request_context->bind_slots;
        const unsigned key = resource.key;
        void* const slot = ::nfs::file::SortedRecordTable::FindFirst(
            key, bind_slots,
            static_cast<int>(reinterpret_cast<unsigned>(bind_owner)), 0, 8);
        if (slot != nullptr) {
            reinterpret_cast<ObjectPackageBindingSlot*>(slot)->object = nullptr;
            SolidSectionRegistry::DropObjectPresence(resource.key);
        }
    }

    reinterpret_cast<ObjectPackageContextPrefix*>(::nfs::Opaque(request))->completed =
        0xffffu;
    SolidSectionRegistry::DetachReferences(transfer);

    UnlinkTransfer(transfer);

    ::nfs::render::RenderResourceFixups::ObjectPackagesDirty() = 1u;
    auto& stats = MutableStatistics();
    stats.objectCount = stats.objectCount - 1u;
    stats.objectPayloadBytes =
        stats.objectPayloadBytes - static_cast<ObjectPackageChunk*>(reply)->payload_bytes;
}

void ObjectPackage::UnlinkTransfer(void* transfer) {
    auto& resource = *static_cast<ObjectPackageTransferPrefix*>(transfer);
    auto* const forward = static_cast<ObjectPackageListNode*>(resource.forward);
    auto* const backward = static_cast<ObjectPackageListNode*>(resource.backward);
    backward->next = forward;
    forward->previous = backward;

}


}  // namespace nfs::file

NFS_BIND_CODE(0x00507460, nfs::file::ObjectPackage::Release);
NFS_DIAGNOSTIC_CODE(0x00507460, nfs::file::ObjectPackage::Release);
