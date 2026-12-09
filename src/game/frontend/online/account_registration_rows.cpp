#include "game/frontend/online/account_registration_detail.h"

namespace nfs::frontend {
using namespace account_registration_detail;
namespace {
enum class RowKind { Text, AccountOption, Toggle };
struct RowConstruction {
    volatile unsigned* originalRecord;
    EnteredFields* heldRecord;
    unsigned textOffset;
    unsigned limit;
    unsigned inputMode;
    unsigned table;
    RowKind kind;
    bool first;
    void* block = nullptr;
    void* result = nullptr;
    volatile bool credited = false;

    static void Construct(void* payload) {
        auto& state = *static_cast<RowConstruction*>(payload);
        const unsigned size = state.kind == RowKind::Text ? 0x18cu : 0x5cu;
        state.block = memory::runtime::Allocate(size);
        if (state.first) {
            // 5217c1: the first allocator can change the incoming record word.
            state.heldRecord = static_cast<EnteredFields*>(Pointer(*state.originalRecord));
        } else {
            // 52180b and subsequent rows reuse the true argument as EH storage.
            *state.originalRecord = reinterpret_cast<unsigned>(state.block);
        }
        state.credited = true;
        state.result = state.block;
        if (state.block != nullptr) {
            switch (state.kind) {
                case RowKind::Text: {
                    const char* text;
                    if (state.inputMode == 0) {
                        text = Text(NFS_AT(rdata_0089C858, 0x78));
                    } else {
                        text = reinterpret_cast<const char*>(state.heldRecord) + state.textOffset;
                    }
                    ConstructHudPanel_589600(state.block, Pointer(state.limit), text,
                                             Pointer(state.inputMode), 1);
                    At<unsigned>(state.block) = state.table;
                    break;
                }
                case RowKind::AccountOption:
                    // This constructor's full pointer result is the appended item.
                    state.result = Construct_5214c0(state.block, 1);
                    break;
                case RowKind::Toggle:
                    static_cast<FEToggleWidget*>(state.block)->Initialize(1);
                    At<unsigned>(state.block) = state.table;
                    break;
            }
        }
        // Each native row state goes straight to -1 before ownership transfer.
        state.credited = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<RowConstruction*>(payload);
        if (state.credited) {
            state.credited = false;
            // Native states 1..6 reload the actual argument on unwind; state 0
            // instead uses the private first-allocation slot at EBP-0x10.
            void* const block = state.first ? state.block : Pointer(*state.originalRecord);
            memory::runtime::Release(block);
        }
    }
    void Run() {
        platform::RunWithRuntimeCleanup(Construct, Release, this);
    }
};
}

void OnlineAccountRegistrationScreen::BuildRows(volatile unsigned* recordCell) {
    RowConstruction userName{recordCell, nullptr, 0, 16, 2,
                             NFS_AT(rdata_0089C76C),
                             RowKind::Text, true};
    userName.Run();
    EnteredFields* const record = userName.heldRecord;
    static_cast<volatile OnlineAccountRegistrationScreen*>(this)->userNameRow =
        AttachSample(&menu, userName.result);

    RowConstruction password{recordCell, record, 0x40, 16, 5,
                             NFS_AT(rdata_0089C76C, 0x38),
                             RowKind::Text, false};
    password.Run();
    AttachSample(&menu, password.result);

    RowConstruction repeated{recordCell, record, 0x60, 16, 5,
                             NFS_AT(rdata_0089C76C, 0x70),
                             RowKind::Text, false};
    repeated.Run();
    AttachSample(&menu, repeated.result);

    RowConstruction email{recordCell, record, 0x80, 50, 4,
                          NFS_AT(rdata_0089C76C, 0xa8),
                          RowKind::Text, false};
    email.Run();
    static_cast<volatile OnlineAccountRegistrationScreen*>(this)->emailRow =
        AttachSample(&menu, email.result);

    RowConstruction option{recordCell, record, 0, 0, 0, 0,
                            RowKind::AccountOption, false};
    option.Run();
    AttachSample(&menu, option.result);

    RowConstruction additionalInput{recordCell, record, 0, 2, 0,
                            NFS_AT(rdata_0089C858, 0x40),
                            RowKind::Text, false};
    additionalInput.Run();
    AttachSample(&menu, additionalInput.result);

    RowConstruction consent{recordCell, record, 0, 0, 0,
                            NFS_AT(rdata_0089C8E0),
                            RowKind::Toggle, false};
    consent.Run();
    menu.AppendEntry(consent.result);
    menu.SetInitialOption(1);
}
}  // namespace nfs::frontend
