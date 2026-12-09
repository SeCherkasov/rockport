#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/online/room_car_selection_detail.h"
#include "game/frontend/widgets/feobject.h"

namespace nfs::frontend {
using namespace room_car_detail;
namespace {
constexpr unsigned kArrowMessage = 0x7eabca56u;
constexpr unsigned kPreviousRow = 0x72619778u;
constexpr unsigned kNextCar = 0xb5971bf1u;
constexpr unsigned kPreviousCar = 0x9120409eu;
constexpr unsigned kNextRow = 0x911c0a4bu;
constexpr unsigned kRestoreCar = 0x911ab364u;
constexpr unsigned kAcceptCar = 0x0c407210u;
constexpr unsigned kLeave = 0x406415e3u;
constexpr unsigned kArrowGroup = 0xa808e057u;
constexpr unsigned kPreviousArrow = 0x001b20c2u;
constexpr unsigned kNextArrow = 0x001b20c3u;

void PublishTo(const char* package, unsigned group, unsigned entry) {
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, group, entry, 1);
}
unsigned Hash(unsigned address) {
    return str::HashUpperUnsigned(reinterpret_cast<const char*>(address));
}
}

void OnlineRoomCarSelection::SelectAndClear(const char* package, unsigned group, unsigned entry) {
    if (package == nullptr) return;
    void* const owner = LookupName(Engine(), package);
    if (owner == nullptr) return;
    auto* const widget = static_cast<FEObject*>(FindByMatcher(owner, reinterpret_cast<const void*>(group)));
    if (widget == nullptr) return;
    void* const script = widget->FindScript(reinterpret_cast<const void*>(entry));
    if (script == nullptr) return;
    widget->MakeScriptCurrent(script, 0);
    At<unsigned>(script, 0x10) = 0;
}

void OnlineRoomCarSelection::Publish(unsigned group, unsigned entry) {
    PublishTo(static_cast<volatile OnlineRoomCarSelection*>(this)->base.packageName, group, entry);
}

void OnlineRoomCarSelection::NotifySelection() {
    void* const sink = static_cast<volatile OnlineRoomCarSelection*>(this)->choices.selectedRow;
    if (sink != nullptr) {
        using Send = void NFS_THISCALL(void*, unsigned);
        CodeAt<Send>(0x00586760u)(sink, 0x249db7b7u);
    }
    choices.RefreshLayout(1);
}

void OnlineRoomCarSelection::HandleArrow(void* const volatile& message) {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    const unsigned which = choices.IndexOfDatum(fields->choices.selectedDatum);
    if (which != 1 && which != 2) return;
    void* const heldMessage = message;
    const unsigned left = Hash(which == 1 ? NFS_AT(rdata_0089EFC0) : NFS_AT(rdata_0089EF98));
    if (At<unsigned>(heldMessage, 0x10) == left) {
        const unsigned backward = 0;
        Advance(backward);
        const char* const package = fields->base.packageName;
        const unsigned group = Hash(NFS_AT(rdata_0089DFD0));
        if (which == 1) SelectAndClear(package, group, 0xe647b375u);
        else PublishTo(package, group, 0xe647b375u);
        return;
    }
    // Native holds the second read across hashing RIGHT1/RIGHT2.
    const unsigned code = At<unsigned>(heldMessage, 0x10);
    const unsigned right = Hash(which == 1 ? NFS_AT(rdata_0089EFAC) : NFS_AT(rdata_0089EF80, 4));
    if (code == right) {
        const unsigned forward = 1;
        Advance(forward);
        const char* const package = fields->base.packageName;
        const unsigned group = Hash(NFS_AT(rdata_0089DFB0));
        PublishTo(package, group, 0xe647b375u);
        return;
    }
    if (which == 1 && code == 0xd9df8591u) {
        Publish(kArrowGroup, kNextArrow);
        choices.Next();
        NotifySelection();
    } else if (which == 2 && code == 0xd9df8590u) {
        Publish(kArrowGroup, kPreviousArrow);
        choices.Previous();
        NotifySelection();
    }
}

void OnlineRoomCarSelection::Finish() {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    const unsigned payload = fields->selectedPayload;
    void* const record = SettingsRecord();
    At<unsigned>(record, 0x10) = payload;
    void* const package = Global<void*>(NFS_AT(data_008F32B0));
    QueueReturn(package);
    ::nfs::frontend::ScreenPackageStack::Pop(Engine(), 1);
    const char* const name = Global<const char*>(NFS_AT(data_008F32B0));
    SelectAndClear(name, 0x5d974277u, 0x001ca7c0u);
}

void OnlineRoomCarSelection::Notify(unsigned message, unsigned first, unsigned, unsigned) {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    switch (message) {
    case kArrowMessage: {
        void* const arrow = reinterpret_cast<void*>(first);
        HandleArrow(arrow);
        return;
    }
    case kPreviousRow:
        Publish(kArrowGroup, kPreviousArrow);
        choices.Previous();
        NotifySelection();
        return;
    case kNextCar: {
        const unsigned forward = 1;
        Advance(forward);
        return;
    }
    case kPreviousCar: {
        const unsigned backward = 0;
        Advance(backward);
        return;
    }
    case kNextRow:
        SelectAndClear(fields->base.packageName, kArrowGroup, kNextArrow);
        choices.Next();
        NotifySelection();
        return;
    case kRestoreCar: {
        void* const record = SettingsRecord();
        fields->selectedPayload = At<unsigned>(record, 0x10);
        RefreshPreview();
        break;
    }
    case kAcceptCar:
    case kLeave:
        break;
    default:
        return;
    }
    Finish();
}
} // namespace nfs::frontend
