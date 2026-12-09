#include "game/race/activities/activity_record_cursor.h"
#include "game/race/objects/gameplay_object.h"

#include "core/hook.h"

namespace nfs::race {
namespace {
ActivityRecordView* CurrentSentinel() {
    // 0x5E16C7 / 0x5E16E2 compare against the freshly loaded global pointer.
    return reinterpret_cast<ActivityRecordView*>(GameplayObjectRegistry::ActivityRecordHead());
}
}  // namespace

unsigned ActivityRecordCursor::Advance() volatile {
    ActivityRecordView* candidate = static_cast<volatile ActivityRecordView*>(node)->next;
    node = candidate;
    while (candidate != CurrentSentinel()) {
        // These are fresh cursor reads, even after publishing the next link.
        const unsigned selector = static_cast<volatile ActivityRecordView*>(node)->selector;
        if ((mask & selector) != 0u) {
            return selector;
        }
        candidate = static_cast<volatile ActivityRecordView*>(node)->next;
        node = candidate;
    }
    node = nullptr;
    // Clearing the position does not replace the native sentinel EAX reply.
    return reinterpret_cast<unsigned>(candidate);
}

unsigned NFS_THISCALL ActivityRecordCursor::AdvanceNative(ActivityRecordCursor* self) {
    return self->Advance();
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e16c0, nfs::race::ActivityRecordCursor::AdvanceNative);
NFS_DIAGNOSTIC_CODE(0x005e16c0, nfs::race::ActivityRecordCursor::AdvanceNative);
