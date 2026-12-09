#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/frontend/widgets/option_rows.h"
#include "game/frontend/online/ea_messenger.h"

#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Counterpart_592410(void*, const void*);
void* SingletonAt9b4c08();
}
namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}
namespace nfs::str {
unsigned HashFormatted(const char*, ...);
}
namespace nfs::frontend {
namespace {
// 0054bd20 borrows the ring record at link-4 and its counterpart by key.
struct __attribute__((may_alias)) DeviceRowsView {
    unsigned char unk_00[0x44];
    OptionRowLink counterparts;
    OptionRowLink rows;
    unsigned char unk_54[0x14];
    OptionDeviceRow* current;
};
static_assert(offsetof(DeviceRowsView, counterparts) == 0x44);
static_assert(offsetof(DeviceRowsView, rows) == 0x4c);
static_assert(offsetof(DeviceRowsView, current) == 0x68);
}

void OptionRows::SelectWidget(const char* format, unsigned row, unsigned key) {
    const char* screen = PackageName();
    unsigned name = str::HashFormatted(format, row);
    if (screen == nullptr) return;
    void* owner = ScreenPackageStack::FindCurrentPackage(screen);
    if (owner == nullptr) return;
    void* widget = static_cast<FEPackage*>(owner)->FindObjectByHash(name);
    if (widget == nullptr) return;
    auto* entry = static_cast<OptionWidgetEntry*>(static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(key)));
    if (entry == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
    static_cast<volatile OptionWidgetEntry*>(entry)->elapsed = 0;
}

void OptionRows::SettleDeviceRows() {
    auto* view = reinterpret_cast<DeviceRowsView*>(screen_);
    OptionDeviceRow* wasCurrent = static_cast<volatile DeviceRowsView*>(view)->current;
    for (unsigned row = 1; row <= 8; ++row) {
        void* link = stl::RingNodeAt_45d380(&view->rows, row - 1);
        if (link == nullptr) continue;
        auto* record = reinterpret_cast<OptionDisplayRow*>(reinterpret_cast<unsigned>(link) - 4u);
        if (record == nullptr) continue;
        // The second lookup is observable: the first call can change the ring.
        void* again = stl::RingNodeAt_45d380(&view->rows, row - 1);
        void* key = again != nullptr ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(again) - 4u) : nullptr;
        auto* counterpart = static_cast<OptionDeviceRow*>(Counterpart_592410(&view->counterparts, key));
        if (counterpart != nullptr && static_cast<volatile OptionDeviceRow*>(counterpart)->isDevice != 0) {
            using Build = void*(void*, unsigned);
            using Publish = void NFS_THISCALL(void*, void*, OptionSessionSummary);
            void* const recordValue = ::nfs::net::SessionRecordLookup::FindByKey(
                SingletonAt9b4c08(), counterpart->deviceKey);
            OptionSessionSummary summary;
            CodeAt<Build>(0x00513bc0u)(&summary, reinterpret_cast<unsigned>(recordValue));
            // 0054bdc6: one display pointer and a 0x27c by-value summary;
            // 0053ede0 returns with ret 0x280.
            PublishMessengerStatus(reinterpret_cast<OnlineEAMessenger*>(screen_),
                reinterpret_cast<unsigned>(static_cast<volatile OptionDisplayRow*>(record)->display), summary);
            if (wasCurrent == counterpart) continue;
            unsigned entryKey = static_cast<volatile OptionDeviceRow*>(counterpart)->alternateName != 0 ? 0x001ca7c0u : 0x00163c76u;
            SelectWidget(reinterpret_cast<const char*>(NFS_AT(rdata_0089DBD8)), row, entryKey);
        } else {
            // STATUS is independent of any refusal while selecting GROUP_FLAG.
            SelectWidget(reinterpret_cast<const char*>(NFS_AT(rdata_0089E20C)), row, 0x0016a259u);
            SelectWidget(reinterpret_cast<const char*>(NFS_AT(rdata_0089DD60)), row, 0x0016a259u);
        }
    }
}

void NFS_THISCALL SettleOptionRowWidgets_54bd20(void* self) {
    OptionRows(self).SettleDeviceRows();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054bd20, nfs::frontend::SettleOptionRowWidgets_54bd20);
NFS_DIAGNOSTIC_CODE(0x0054bd20, nfs::frontend::SettleOptionRowWidgets_54bd20);
