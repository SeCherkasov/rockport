#include "game/frontend/widgets/option_rows.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/frontend/online/ea_messenger.h"
#include "core/hook.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL ScrollNext_5a8c50(void*);
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void*);
void* SingletonAt9b4c08();
}
namespace nfs::frontend {
namespace {
// Observed caller cells of 00557280, not a second owner for the embedded list.
struct __attribute__((may_alias)) DeviceSelection {
    unsigned char unk_00[0x68];
    OptionDeviceRow* current;
    unsigned char unk_6c[0x98];
    unsigned enabled;
};
static_assert(offsetof(DeviceSelection, current) == 0x68);
static_assert(offsetof(DeviceSelection, enabled) == 0x104);
}

void OptionRows::ScrollAndApplyDevice(int direction) {
    auto* fields = reinterpret_cast<volatile DeviceSelection*>(screen_);
    if (fields->enabled == 0) return;
    void* list = reinterpret_cast<unsigned char*>(screen_) + 0x44;
    if (direction < 0) DispatchEdgeCode_5a8cb0(list);
    else if (direction > 0) ScrollNext_5a8c50(list);

    OptionDeviceRow* current = fields->current;
    const unsigned level = reinterpret_cast<unsigned>(::nfs::net::SessionRecordLookup::FindByKey(
        SingletonAt9b4c08(), current->deviceKey));
    using Fetch = void*(void*, unsigned);
    // Native scratch is 0x280; the returned pointer, not necessarily scratch,
    // supplies the by-value 0x27c argument (005572ef..00557319).
    alignas(unsigned) unsigned char scratch[0x280];
    auto* summary = static_cast<const OptionSessionSummary*>(CodeAt<Fetch>(0x00513bc0u)(scratch, level));
    PublishMessengerSelection(reinterpret_cast<OnlineEAMessenger*>(screen_), *summary);
    SettleDeviceRows();
}
}  // namespace nfs::frontend

namespace nfs::sweep48 {
void NFS_THISCALL ScrollThenApply_557280(void* self, int direction) {
    frontend::OptionRows(self).ScrollAndApplyDevice(direction);
}
}
NFS_BIND_CODE(0x00557280, nfs::sweep48::ScrollThenApply_557280);
NFS_DIAGNOSTIC_CODE(0x00557280, nfs::sweep48::ScrollThenApply_557280);
