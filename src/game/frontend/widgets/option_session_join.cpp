#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }

namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(address);
}
void* Offset(void* object, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const char* Localised(unsigned key) { return ::nfs::frontend::language::LookupText(key); }
const char* Package(OptionScrollScreen* screen) {
    return static_cast<volatile OptionScrollScreen*>(screen)->base.packageName;
}
const char* SessionPassword() { return Global<const char*>(NFS_AT(bss_0091CA74)); }
void* JoinState() { return Offset(Global<void*>(NFS_AT(bss_0091CF90)), 0x134); }
}

void* OptionScrollScreen::ResolveSessionForJoin() {
    using SelectedText = const char* NFS_THISCALL(void*);
    using Lookup = void* NFS_THISCALL(void*, void*);
    if (CodeAt<SelectedText>(0x00586d90u)(&scrollRegion) == nullptr)
        return nullptr;
    const char* const text = CodeAt<SelectedText>(0x00586d90u)(&scrollRegion);
    if (str::Compare(text, Text(NFS_AT(sharedZeroSentinel))) == 0)
        return nullptr;
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    At<unsigned>(settings, 0x13c) = 1;
    const char* const selected = CodeAt<SelectedText>(0x00586d90u)(&scrollRegion);
    void* const datum = scrollRegion.FindDatum(selected);
    void* const name = Offset(datum, 0x1c);
    void* const source = sweep13::GetSingleton_79bac0();
    return CodeAt<Lookup>(0x00796280u)(source, name);
}

void OptionScrollScreen::AskSessionPing(unsigned message) {
    using Ask = void(void*, const char*, int, unsigned, unsigned, unsigned,
                     unsigned, unsigned, int, const char*, ...);
    static_cast<volatile OptionScrollScreen*>(this)->field_258 = 1;
    const char* const package = Package(this);
    const char* const text = Localised(message);
    // Native 5361CF cleans eleven words: the localization key is also vararg0.
    CodeAt<Ask>(0x00598bb0u)(const_cast<char*>(package), Text(NFS_AT(sharedZeroSentinel)),
        1, 0x70e01038u, 0x417b25e4u, 0xbd6234afu, 0xf7f19667u, 0xf7f19667u,
        0, text, message);
}

bool OptionScrollScreen::ConfirmSessionPing(void* entry) {
    using LookupPing = int* NFS_THISCALL(void*, unsigned);
    if (static_cast<volatile OptionScrollScreen*>(this)->field_1a8 != 1)
        return false;
    const unsigned key = At<unsigned>(entry, 0);
    void* const source = sweep13::GetSingleton_79bac0();
    int* const pingEntry = CodeAt<LookupPing>(0x00796220u)(source, key);
    if (pingEntry == nullptr)
        return false;
    const int ping = *static_cast<volatile int*>(pingEntry);
    if (ping == -2 || ping == -1) {
        AskSessionPing(0x243f8e1eu);
        return true;
    }
    if (ping > 0xaf) {
        AskSessionPing(0xa492ae15u);
        return true;
    }
    return false;
}

bool OptionScrollScreen::PromptForSessionPassword(void* entry, const char*& password) {
    using Open = void NFS_THISCALL(void*, const char*, unsigned, int, int);
    const unsigned char flags = At<unsigned char>(entry, 0xc);
    password = SessionPassword();
    if ((flags & 2u) == 0 || password != nullptr)
        return false;
    static_cast<volatile OptionScrollScreen*>(this)->field_258 = 1;
    void* const stack = Global<void*>(NFS_AT(publishedFrontendController));
    ScreenPackageStack::PushAs<Open>(stack, Text(NFS_AT(rdata_0089DCD4)), 0, 0, 0);
    return true;
}

void OptionScrollScreen::StoreSessionPassword(const char* password) {
    using Copy = void(char*, const char*);
    void* const state = JoinState();
    const char* const blank = Text(NFS_AT(sharedZeroSentinel));
    CodeAt<Copy>(0x00460c70u)(static_cast<char*>(Offset(state, 0x11)),
                            password != nullptr ? password : blank);
    const char* const second = SessionPassword();
    CodeAt<Copy>(0x00460c70u)(static_cast<char*>(Offset(state, 0x1e)),
                            second != nullptr ? second : blank);
    const char* const third = SessionPassword();
    At<unsigned char>(state, 0x10) = static_cast<unsigned char>(third != nullptr);
}

int OptionScrollScreen::RequestSessionJoin(void* entry) {
    using Request = int NFS_THISCALL(void*, void*, const char*, void*, void*);
    // Native 536250 reloads after publishing the password-present byte at53624D.
    const char* const password = SessionPassword();
    void* const name = Offset(entry, 0x28);
    void* const source = sweep13::GetSingleton_79bac0();
    return CodeAt<Request>(0x0079ee50u)(source, name, password,
                                       CodeAddress<void*>(0x00513120u), this);
}

void OptionScrollScreen::ShowSessionJoinFailure() {
    using Report = void(void*, unsigned, int, unsigned, unsigned, unsigned,
                        const char*, ...);
    const char* const package = Package(this);
    const char* const text = Localised(0xe3a9ab2au);
    // Native 536299 cleans eight words, including the localization key vararg.
    CodeAt<Report>(0x00598970u)(const_cast<char*>(package), NFS_AT(sharedZeroSentinel),
        1, 0x417b2601u, 0x0b1fb0b6u, 0x0b1fb0b6u, text, 0xe3a9ab2au);
}

void OptionScrollScreen::PublishSessionJoinPending(void* entry) {
    using Advance = void NFS_THISCALL(void*, unsigned);
    using Label = const char* NFS_THISCALL(void*, void*);
    using Show = void*(void*, unsigned, int, const char*, ...);
    CodeAt<Advance>(0x0056e300u)(JoinState(), 3);
    auto* const fields = static_cast<volatile OptionScrollScreen*>(this);
    void* const shown = fields->field_19c;
    if (shown != nullptr) {
        OwnedDialogSession::Dismiss(shown);
        fields->field_19c = nullptr;
    }
    const char* const package = Package(this);
    void* const source = sweep13::GetSingleton_79bac0();
    const char* const name = CodeAt<Label>(0x0078bce0u)(source, entry);
    const char* const text = Localised(0xd48fba40u);
    // The borrowed name is the fifth word of the native Show packet.
    fields->field_19c = CodeAt<Show>(0x00598590u)(const_cast<char*>(package),
        NFS_AT(sharedZeroSentinel), 1, text, name);
}

void OptionScrollScreen::JoinSelectedSession() {
    void* const entry = ResolveSessionForJoin();
    if (entry == nullptr || ConfirmSessionPing(entry))
        return;
    const char* password;
    if (PromptForSessionPassword(entry, password))
        return;
    StoreSessionPassword(password);
    if (RequestSessionJoin(entry) < 0) {
        ShowSessionJoinFailure();
        return;
    }
    PublishSessionJoinPending(entry);
}

namespace {
void NFS_THISCALL JoinOptionSession(void* screen) {
    static_cast<OptionScrollScreen*>(screen)->JoinSelectedSession();
}
}
} // namespace nfs::frontend
NFS_BIND_CODE(0x005360f0, nfs::frontend::JoinOptionSession);
NFS_DIAGNOSTIC_CODE(0x005360f0, nfs::frontend::JoinOptionSession);
