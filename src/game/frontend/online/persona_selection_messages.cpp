#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/persona_selection_detail.h"
#include "game/net/accounts/persona_deletion_request.h"

namespace nfs::frontend {
using namespace persona_detail;
namespace persona_detail {
void ResetName(PersonaRow* persona) {
    const char* const name = Text(FindOrFallback(0x9700a5ad));
    shape18::CopyNameInto<0x4c, 0x9b>(persona, name);
    using Commit = void NFS_THISCALL(void*);
    const unsigned table = static_cast<volatile PersonaRow*>(persona)->table;
    CodeAt<Commit>(At<unsigned>(Pointer(table), 0xc))(persona);
}
void ClearCurrentChild(void* entry, unsigned key) {
    if (entry == nullptr) return;
    void* const child = static_cast<::nfs::frontend::FEObject*>(entry)->FindScript(Pointer(key));
    if (child == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(entry)->MakeScriptCurrent(child, 0);
    At<unsigned>(child, 0x10) = 0;
}
void PostFailure(const char* heldPackage, unsigned key) {
    const unsigned caption = FindOrFallback(key);
    ShowOneButton_598970(reinterpret_cast<unsigned>(heldPackage), NFS_AT(sharedZeroSentinel),
                        1, 0x417b2601, ~0u, ~0u, caption, key);
}
}  // namespace persona_detail

void PersonaSelectionScreen::CancelRequest() {
    auto* const screen = View(this);
    void* const heldRequest = screen->request;
    if (heldRequest != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(heldRequest);
        screen->request = nullptr;
    }
    CopyName<0xc0, 0x84>(Settings(), Empty());
    // Existing observer boundary: thiscall, one borrowed status pointer, RET4.
    CodeAt<void NFS_THISCALL(void*, void*)>(0x00796c00u)(
        net::OnceObject_7939a0(), &requestStatus);
    Emit(0xc9d30688, Package(this), -1);
}
void PersonaSelectionScreen::LeaveNaming() {
    const char* const heldPackage = Package(this);
    View(this)->naming = 0;
    sweep07::SelectAndClear(heldPackage, Pointer(0x95016184));
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x42adb44c, 0x5dc29751);
}
void PersonaSelectionScreen::DeletePersona(volatile unsigned& replyWord) {
    auto* const screen = View(this);
    PersonaRow* const persona = Selected(this);
    if (static_cast<volatile PersonaRow*>(persona)->existing != 1) return;
    const char* const name = persona->name;
    screen->naming = 0;
    const int answer = net::PersonaDeletionRequest::Start(
        static_cast<char*>(net::OnceObject_7939a0()), name, CodeAddress<void*>(0x00520540), this);
    if (answer < 0) {
        const char* const heldPackage = Package(this);
        screen->naming = 1;
        PostFailure(heldPackage, 0x167bcf0b);
        return;
    }
    const char* const heldPackage = Package(this);
    const unsigned caption = FindOrFallback(0xb709aca9);
    // Existing four-word variadic dialog boundary, 0x598590.
    screen->request = Pointer(CodeAt<unsigned(void*, void*, void*, void*, ...)>(0x00598590u)(
        const_cast<char*>(heldPackage), Pointer(NFS_AT(sharedZeroSentinel)), Pointer(1),
        Pointer(caption), name));
    // Native 0x549E19 writes the BYTE of the real fourth incoming word.
    *reinterpret_cast<volatile unsigned char*>(&replyWord) = 0;
    sweep52::Apply_534210(this, const_cast<const char*>(
        reinterpret_cast<const volatile char*>(&replyWord)));
    LeaveNaming();
}
void PersonaSelectionScreen::ClearBackingSelection() {
    if (At<unsigned>(LoginState(), 4) != 2) {
        void* const heldPackage = View(this)->menu.package;
        MainMenuTransition::Request(heldPackage, heldPackage, 0x9141, nullptr, nullptr, nullptr, nullptr);
    }
    for (int index = 2; index <= 4; ++index) {
        char name[0x20];
        str::Format(name, Text(NFS_AT(rdata_0089E7C8)), index);
        const char* const heldPackage = Package(this);
        const unsigned key = str::HashUpperUnsigned(name);
        if (heldPackage == nullptr) continue;
        void* const package = LookupName(Engine(), heldPackage);
        if (package != nullptr)
            ClearCurrentChild(FindByMatcher(package, Pointer(key)), 0x7ab5521a);
    }
}
void PersonaSelectionScreen::SelectPersona() {
    auto* const screen = View(this);
    PersonaRow* const persona = Selected(this);
    if (persona == nullptr || static_cast<volatile PersonaRow*>(persona)->existing == 0 ||
        screen->selectionPending != 0 || screen->naming != 0) return;
    screen->selectionPending = 1;
    CopyName<0xc0, 0x84>(Settings(), persona->name);
    Emit(0x587c018b, Package(this), -4);
}
void PersonaSelectionScreen::BeginNaming() {
    auto* const directory = PersonaDirectory::Borrow(net::OnceObject_794790());
    if (static_cast<volatile PersonaDirectory*>(directory)->count <= 0) return;
    const char* const heldPackage = Package(this);
    View(this)->naming = 1;
    sweep07::SelectAndMark(heldPackage, Pointer(0x95016184));
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x42adb44c, 0x50eac1e3);
    void* const dialogPackage = View(this)->menu.package;
    const unsigned caption = FindOrFallback(0x46527fd0);
    PostWithFlag_598bb0(dialogPackage, Pointer(NFS_AT(sharedZeroSentinel)), Pointer(1),
                       Pointer(0x70e01038), Pointer(0x417b25e4), Pointer(0x347820ba),
                       Pointer(0x34dc1bcf), Pointer(0x34dc1bcf), Pointer(1), Pointer(caption), Pointer(0x46527fd0));
}
void PersonaSelectionScreen::Back() {
    auto* const screen = View(this);
    if (screen->naming != 0) {
        const char* const heldPackage = Package(this);
        screen->naming = 0;
        Emit(0xaf0bbd92, heldPackage, -1);
    } else if (screen->menu.inputEnabled != 0) {
        ChangeToPrevScreen_5335d0(LoginState());
    }
}
void PersonaSelectionScreen::ResetEditedName(void* target) {
    PersonaRow* const persona = Selected(this);
    const char* const placeholder = Text(FindOrFallback(0x9700a5ad));
    str::CopyN(persona->name, placeholder, 0x9b);
    using Commit = void NFS_THISCALL(void*);
    const unsigned table = static_cast<volatile PersonaRow*>(persona)->table;
    CodeAt<Commit>(At<unsigned>(Pointer(table), 0xc))(persona);
    ClearCurrentChild(target, 0x249db7b7);
}
void PersonaSelectionScreen::CreatePersona() {
    auto* const screen = View(this);
    PersonaRow* const persona = Selected(this);
    const char* const name = persona->name;
    if (str::Length(name) == 0) {
        ResetName(persona);
        return;
    }
    const char* const heldPackage = Package(this);
    const unsigned caption = FindOrFallback(0x17828bea);
    screen->request = ShowOneButton_598970(reinterpret_cast<unsigned>(heldPackage),
        NFS_AT(sharedZeroSentinel), 1, 0x1a294dad, 0x1fab5998, 0x1fab5998, caption, name);
    const int status = net::QueuePersona_798f10(
        static_cast<char*>(net::OnceObject_7939a0()), name, CodeAddress<int>(0x005343b0),
        reinterpret_cast<int>(this));
    screen->requestStatus = status;
    if (status >= 0) return;
    ::nfs::frontend::OwnedDialogSession::Dismiss(screen->request);
    const char* const again = Package(this);
    screen->request = nullptr;
    PostFailure(again, 0x150dfd4c);
    ResetName(persona);
}
void PersonaSelectionScreen::AdvanceAfterSelection() {
    auto* const screen = View(this);
    if (screen->selectionPending == 0 || screen->menu.inputEnabled == 0) return;
    At<unsigned char>(LoginState(), 0xc) = 0;
    At<unsigned char>(LoginState(), 0xd) = 1;
    ChangeToNextScreen_533560(LoginState());
    screen->selectionPending = 0;
}
void PersonaSelectionScreen::RefreshSelectedPersona() {
    auto* const screen = View(this);
    PersonaRow* const persona = Selected(this);
    if (persona == nullptr) return;
    void* const previous = screen->lastPersona;
    if (previous != nullptr && previous == persona) return;
    screen->lastPersona = persona;
    sweep52::Apply_534210(this, reinterpret_cast<const char*>(&persona->existing));
}
void PersonaSelectionScreen::HandleMessage(unsigned message, unsigned first, unsigned second,
                                           volatile unsigned& third) {
    // The native body holds message and first before calling its menu base.
    menu.HandleMessage(message, Pointer(first), second, third);
    switch (message) {
        case 0x2c0e485b:
            CodeAt<void(void*)>(0x00533460u)(View(this)->menu.package);
            break;
        case 0x1fab5998: CancelRequest(); break;
        case 0x347820ba: {
            void* const heldPackage = View(this)->menu.package;
            const unsigned caption = FindOrFallback(0x10a27a02);
            PostWithFlag_598bb0(heldPackage, Pointer(NFS_AT(sharedZeroSentinel)), Pointer(1),
                Pointer(0x70e01038), Pointer(0x417b25e4), Pointer(0x34dc1bec),
                Pointer(0x34dc1bcf), Pointer(0x34dc1bcf), Pointer(1), Pointer(caption), Pointer(0x10a27a02));
            break;
        }
        case 0x34dc1bcf: LeaveNaming(); break;
        case 0x34dc1bec: DeletePersona(third); break;
        case 0x35f8620b: ClearBackingSelection(); break;
        case 0x0c407210:
        case 0x406415e3: SelectPersona(); break;
        case 0xc519bfc0:
        case 0xc519bfc3: BeginNaming(); break;
        case 0x911ab364:
        case 0xaa54bf29: Back(); break;
        case 0xc9d30688: ResetEditedName(Pointer(first)); break;
        case 0xda5b8712: CreatePersona(); break;
        case 0xe1fde1d1: AdvanceAfterSelection(); break;
        default: break;
    }
    RefreshSelectedPersona();
}
}  // namespace nfs::frontend
