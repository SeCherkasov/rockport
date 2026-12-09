#include "game/frontend/messages/sms_mailbox_detail.h"
#include "game/frontend/screens/screen_stack.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend {
void* NFS_THISCALL Construct_588100(void*, unsigned);
void NFS_THISCALL Construct_5881c0(void*, void*, void*);
void* NFS_THISCALL Link_5881f0(void*, void*);
namespace {
using namespace sms_detail;
void* ResolveRowWidget(SmsMailboxScreen* screen, unsigned key, int kind) {
    const char* const name = static_cast<volatile SmsMailboxScreen*>(screen)->base.packageName;
    if (name == nullptr) return nullptr;
    void* const root = ScreenPackageStack::FindCurrentPackage(name);
    if (root == nullptr) return nullptr;
    void* const found = FindWidget(root, key);
    return found != nullptr && At<int>(found, 0x18) == kind ? found : nullptr;
}
}
using namespace sms_detail;
struct SmsMailboxScreen::RowConstruction {
    void* block;
    volatile unsigned* groupCell;
    void* icon;
    void* text;
    bool credited = true;
    SmsRecord* record = nullptr;
    bool datum = false;
};
void SmsMailboxScreen::ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void SmsMailboxScreen::ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.block != nullptr) {
        if (state.datum) {
            Construct_5881c0(state.block, nullptr, nullptr);
            At<unsigned>(state.block, 0) = NFS_AT(rdata_0089C40C);
            At<void*>(state.block, 0x18) = state.record;
        } else {
            Construct_588100(state.block, *state.groupCell);
            At<unsigned>(state.block, 0) = NFS_AT(rdata_0089C40C, 8);
            At<void*>(state.block, 0x14) = state.icon;
            At<void*>(state.block, 0x18) = state.text;
        }
    }
    state.credited = false;
}
void SmsMailboxScreen::AddRow(volatile unsigned& numberCell) {
    const int number = static_cast<int>(numberCell);
    const unsigned group = str::HashFormatted(Text(NFS_AT(rdata_0089D984)), number);
    const unsigned icon = str::HashFormatted(Text(NFS_AT(rdata_0089D970)), number);
    const unsigned text = str::HashFormatted(Text(NFS_AT(rdata_0089D960)), number);
    // Native 531A01/531A07 publishes the group into the original number cell.
    numberCell = PointerBits(ResolveRowWidget(this, group, 5));
    void* const iconNode = ResolveRowWidget(this, icon, 1);
    void* const textNode = ResolveRowWidget(this, text, 2);
    RowConstruction state{memory::runtime::Allocate(0x1c), &numberCell, iconNode, textNode};
    platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    Link_5881f0(&messages, state.block);
}

void SmsMailboxScreen::AppendRecord(SmsRecord* volatile& recordCell) {
    SmsRecord* const record = recordCell;
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    if (fields->careerCategory != 0) {
        if (fields->selectedCareer == 0xff)
            fields->selectedCareer = At<unsigned char>(record, 0);
    } else if (fields->selectedOther == 0xff) {
        fields->selectedOther = At<unsigned char>(record, 0);
    }
    void* const notice = memory::runtime::Allocate(0x1c);
    recordCell = static_cast<SmsRecord*>(notice);
    RowConstruction state{notice, nullptr, nullptr, nullptr, true, record, true};
    platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    messages.AppendDatum(notice);
    if ((At<unsigned char>(record, 1) & 2u) != 0) {
        // The count is deliberately re-read after AppendDatum's callbacks.
        using Count = unsigned NFS_THISCALL(const void*, const void*);
        const unsigned size = CodeAt<Count>(0x0045d3a0u)(&messages.data, nullptr);
        void* const last = messages.DatumAt(static_cast<int>(size - 1u));
        At<unsigned char>(last, 0x17) = 1;
    }
}

}  // namespace nfs::frontend
