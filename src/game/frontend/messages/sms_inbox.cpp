#include "game/message/events/event_record_storage.h"
#include "game/frontend/messages/sms_inbox.h"

#include "core/original.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
void* NFS_THISCALL Construct_631420(void* self, int id);
}

namespace nfs::frontend {
namespace {
struct __attribute__((may_alias)) ProfileSelection {
    unsigned char unk_00[0x10];
    void* profile;
};
struct __attribute__((may_alias)) ProfileInboxPrefix {
    unsigned char unk_00[0xa8];
    SmsInbox inbox;
};
static_assert(offsetof(ProfileSelection, profile) == 0x10);
static_assert(offsetof(ProfileInboxPrefix, inbox) == 0xa8);

struct SmsEventConstruction {
    void* storage;
    int id;
    bool show;
    bool armed;
};

void ReleaseFailedEvent(void* payload) {
    auto& operation = *static_cast<SmsEventConstruction*>(payload);
    if (operation.armed) {
        operation.armed = false;
        message::EventArena::Account(operation.storage);
    }
}

void ConstructEvent(void* payload) {
    auto& operation = *static_cast<SmsEventConstruction*>(payload);
    operation.armed = true;
    if (operation.storage != nullptr) {
        if (operation.show) {
            message::Construct_631420(operation.storage, operation.id);
        } else {
            ::nfs::message::EventRecordStorage::InitializeOne(
                operation.storage,
                NFS_AT_INT(rdata_008A690C, __builtin_offsetof(::nfs::copy::Rdata_008A690C, field_10)),
                reinterpret_cast<void*>(static_cast<unsigned>(operation.id)));
        }
    }
    operation.armed = false;
}
}  // namespace

SmsInbox& SmsInbox::Current() {
    auto* const selection = *reinterpret_cast<ProfileSelection**>(
        NFS_AT(bss_0091CF90));
    return static_cast<ProfileInboxPrefix*>(selection->profile)->inbox;
}

SmsRecord* SmsInbox::Find(unsigned id) {
    return id < 150u ? &records[id] : nullptr;
}

unsigned short SmsInbox::NextSequence() {
    return ++lastSequence;
}

unsigned char SmsRecord::ShouldDisplay() const {
    static constexpr unsigned char answers[28] = {
        0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
    };
    const unsigned index = static_cast<unsigned>(kind) - 0x6eu;
    return index < 28 ? answers[index] : 1;
}

void SmsInbox::DeliverDirect(int id) {
    SmsRecord* const record = Current().Find(static_cast<unsigned>(id));
    if (record == nullptr || record->status != 0) {
        return;
    }
    record->status = 2;
    record->sequence = Current().NextSequence();
    SmsEventConstruction operation{
        message::EventArena::Allocate(12), id, false, false};
    platform::RunWithRuntimeCleanup(ConstructEvent, ReleaseFailedEvent, &operation);
}

// Queued SMS uses the same native partial-construction accounting as direct
// delivery, but constructs the event that opens the frontend screen.
void SmsInbox::Show(int id) {
    SmsEventConstruction operation{
        message::EventArena::Allocate(12), id, true, false};
    platform::RunWithRuntimeCleanup(ConstructEvent, ReleaseFailedEvent, &operation);
}

}  // namespace nfs::frontend
