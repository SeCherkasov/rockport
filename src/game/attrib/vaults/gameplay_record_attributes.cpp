#include "game/attrib/vaults/gameplay_records.h"

#include "core/hash.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/default_value.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {

template<class Record>
struct AttributeRead {
    Record* record;
    CollectionHandle handle;
    bool handleArmed;
};

template<class Record>
void ReleaseHandle(void* payload) {
    auto& operation = *static_cast<AttributeRead<Record>*>(payload);
    if (operation.handleArmed) {
        operation.handleArmed = false;
        operation.handle.Release();
    }
}

const void* AttributeValue(CollectionHandle& handle, unsigned key) {
    const void* value = handle.ValuePointer(key, 0);
    return value != nullptr ? value : DefaultValuePtr(4);
}

void LoadMilestoneAttributes(void* payload) {
    auto& operation = *static_cast<AttributeRead<MilestoneRecord>*>(payload);
    auto& record = *operation.record;
    operation.handle.BindByKey(0x5cea9d46u, record.collectionKey, 8);
    operation.handleArmed = true;
    const char* const name = *static_cast<const char* const*>(
        AttributeValue(operation.handle, 0x704f72e8u));
    record.nameHash = HashString(name);
    record.phase = MilestonePhase::Available;
    record.binNumber = *static_cast<const unsigned short*>(
        AttributeValue(operation.handle, 0x6ce23062u));
    const unsigned value = *static_cast<const unsigned*>(
        AttributeValue(operation.handle, 0x8445af47u));
    const unsigned nameHash = record.nameHash;
    record.thresholdBits = value;
    record.reachedValueBits = 0;

    stl::TreeNode<stl::Node24::Value>* found;
    GameplayManager::Current()->Tree98().Find<stl::Node24>(&found, &nameHash);
    // A miss deliberately reads the sentinel's byte, as original5ee327 does.
    const auto* const flags = reinterpret_cast<const unsigned char*>(&found->value.rest[3]);
    if ((*flags & 1u) != 0) {
        record.flags |= 1u;
    }
    ReleaseHandle<MilestoneRecord>(payload);
}

void LoadSpeedTrapAttributes(void* payload) {
    auto& operation = *static_cast<AttributeRead<SpeedTrapRecord>*>(payload);
    auto& record = *operation.record;
    operation.handle.BindByKey(0x5cea9d46u, record.collectionKey, 8);
    operation.handleArmed = true;
    record.unk_08 = *static_cast<const unsigned*>(
        AttributeValue(operation.handle, 0x52dc742cu));
    record.flags = 0;
    record.binNumber = *static_cast<const unsigned short*>(
        AttributeValue(operation.handle, 0x6ce23062u));
    const float value = *static_cast<const float*>(
        AttributeValue(operation.handle, 0xc3710777u));
    long double scaled = static_cast<long double>(value) *
        *reinterpret_cast<const float*>(NFS_AT(rdata_008A0294));
    // Complete the x87 operation while native cleanup still owns the handle.
    // A memory barrier alone would allow GCC to move the multiplication.
    asm volatile("" : "+t"(scaled) : : "memory");
    record.triggeredValueBits = 0;
    // Original5e5942 disarms before the sole float rounding/store at5e594a.
    operation.handleArmed = false;
    record.thresholdSpeed = static_cast<float>(scaled);
    operation.handle.Release();
}

template<class Record>
void ReadAttributes(Record* record, void (*load)(void*)) {
    AttributeRead<Record> operation;
    operation.record = record;
    operation.handleArmed = false;
    platform::RunWithRuntimeCleanup(load, ReleaseHandle<Record>, &operation);
}

}  // namespace

void MilestoneRecord::Initialize() {
    nameHash = 0;
    collectionKey = 0;
    phase = MilestonePhase::Inactive;
    flags = 0;
    binNumber = 0;
    thresholdBits = 0;
    reachedValueBits = 0;
}

void MilestoneRecord::Refresh(unsigned key) {
    collectionKey = key;
    LoadAttributes();
}

void MilestoneRecord::LoadAttributes() {
    ReadAttributes(this, LoadMilestoneAttributes);
}

void SpeedTrapRecord::Initialize() {
    flags = 0;
    binNumber = 0;
    collectionKey = 0;
    unk_08 = 0;
    thresholdSpeed = 0;
    triggeredValueBits = 0;
}

void SpeedTrapRecord::Refresh(unsigned key) {
    collectionKey = key;
    LoadAttributes();
}

void SpeedTrapRecord::LoadAttributes() {
    ReadAttributes(this, LoadSpeedTrapAttributes);
}

}  // namespace nfs::attrib
