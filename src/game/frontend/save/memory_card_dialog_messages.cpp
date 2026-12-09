#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
#include "game/frontend/save/memcard_prompt_text.h"
namespace nfs::frontend {
using namespace memory_card_dialog_detail;
namespace {
enum Message : unsigned {
    Request = 0x0c407210,
    Step = 0x35f8620b,
    Refresh = 0x3a2be557,
    Button = 0xc502df5d,
    CloseDialog = 0x54b3ac6c,
    Leave = 0xc98356ba,
    NameAccepted = 0xda5b8712,
    NameCancelled = 0xc9d30688,
    ExitComplete = 0xe1fde1d1,
    CorruptProfile = 0xf35d144e
};
}

void MemoryCardDialogScreen::DismissDialog() {
    if (View(this)->dialogPublished != 0) {
        const char* const package = Package(this);
        View(this)->dialogPublished = 0;
        Emit(Engine(), 0x4f3559b5, package, -4, 0xff);
        const unsigned char published = View(this)->dialogPublished;
        At<unsigned char>(Pending(), 0x26) = published;
    }
}

void MemoryCardDialogScreen::AcceptProfileName() {
    str::Copy(profileName, GetEditedString_586550(this));
    Name_56da30(At<void*>(Profile(), 0x10), profileName, 1);
    shape21::HeapFreeFieldThenClear<0x128>(Profile());
    At<unsigned char>(Profile(), 3) = 1;
    DispatchState(4);
}

void MemoryCardDialogScreen::CancelProfileName() {
    const unsigned flags = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
    void* const profile = Profile();
    if ((flags & 0xf0u) == 0x60u && At<unsigned char>(profile, 3) == 0) {
        DispatchState(2);
    } else if ((flags & 0x60u) != 0 && At<unsigned char>(profile, 3) != 0) {
        DispatchState(1);
    } else {
        ::nfs::frontend::FEString::Format(View(this)->keyboard.keyboardPanel,
                             reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        View(this)->awaitingName = 1;
    }
}

void MemoryCardDialogScreen::Notify(unsigned message, void* second, unsigned third, unsigned fourth) {
    // Direct C++ callers own this outgoing packet; the native front borrows its actual packet.
    volatile unsigned arguments[4] = {message, reinterpret_cast<unsigned>(second), third, fourth};
    NotifyBorrowed(arguments);
}

void MemoryCardDialogScreen::NotifyBorrowed(volatile unsigned* arguments) {
    const unsigned message = arguments[0];
    void* const second = reinterpret_cast<void*>(arguments[1]);
    const unsigned third = arguments[2];
    if (message != Request && At<unsigned>(Pending(), 0x40) == 0) {
        keyboard.Notify(arguments);
    }
    switch (message) {
        case Step:
        case Refresh:
            StepCardOperation();
            return;
        case Request: {
            // The native caller reads this forwarded word; the action ignores it.
            (void)arguments[3];
            View(this)->buttonActive = 0;
            Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::PendingValue())) = third;
            HandlePendingAction(second, 0);
            return;
        }
        case Button:
            View(this)->buttonActive = 1;
            TranslateButton(second);
            return;
        case CloseDialog:
            DismissDialog();
            // 564166..186 rewrites the actual caller-visible four-word packet.
            arguments[3] = 0;
            arguments[2] = 0;
            arguments[1] = 0;
            arguments[0] = NFS_AT(rdata_0089B810);
            ::nfs::frontend::ScreenPackageStack::Push(Engine(), reinterpret_cast<unsigned char*>(arguments[0]),
                              reinterpret_cast<void*>(arguments[1]),
                              reinterpret_cast<void*>(arguments[2]), static_cast<char>(arguments[3]));
            return;
        case Leave:
            if (View(this)->awaitingName != 0) {
                const char* const package = Package(this);
                View(this)->awaitingName = 0;
                Emit(Engine(), 0x8867412d, package, -1, 0xff);
            }
            return;
        case NameAccepted:
            AcceptProfileName();
            return;
        case NameCancelled:
            CancelProfileName();
            return;
        case ExitComplete:
            CompleteExit();
            return;
        case CorruptProfile:
            MemcardPromptText::ShowCorruptProfile(this);
            return;
        default:
            return;
    }
}
}  // namespace nfs::frontend
