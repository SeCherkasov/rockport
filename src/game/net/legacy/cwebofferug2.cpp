#include "game/frontend/original_data/objects.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/legacy/cwebofferug2.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

}  // namespace nfs::frontend
namespace nfs::net {
int Shut_8428e0(void* offer);
}  // namespace nfs::net
namespace nfs::str {
int ToLong(const char* text);
}  // namespace nfs::str



// CWebOfferUG2, unassigned_00.obj.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0056C6E0 DismissDialog: cdecl, one word.
using Dismiss78dec0Fn = void(void* dialog);
// 0x00460F80 bStrToLong: cdecl, one word.
using ToLong78dec0Fn = int(const char* text);
// 0x0056BC10 GetLocalizedString: cdecl, one word.
// 0x00598A30: cdecl, six words here -- posts a dialog, answers it.
using Post78dec0Fn = void*(void* owner, const void* style, int kind,
                           unsigned first, unsigned second,
                           const char* text);

// A "0x..." text is a string id: bStrToLong, then GetLocalizedString.
bool IsIdText_78dec0(const char* text) {
    return text[0] == 0x30 && text[1] == 0x78;
}

}  // namespace

// The default offer ignores promo and credit transactions.
__attribute__((naked, noipa)) void NFS_THISCALL CWebOfferUG2::StartPromo(CWebOfferUG2*, unsigned) {
    asm volatile("ret $4");
}

__attribute__((naked, noipa)) void NFS_THISCALL CWebOfferUG2::StartCredit(CWebOfferUG2*, unsigned) {
    asm volatile("ret $4");
}

__attribute__((naked, noipa)) void NFS_THISCALL CWebOfferUG2::EndPromo(CWebOfferUG2*) {
    asm volatile("ret");
}

__attribute__((naked, noipa)) void NFS_THISCALL CWebOfferUG2::EndCredit(CWebOfferUG2*) {
    asm volatile("ret");
}

__attribute__((naked, noipa)) void CWebOfferUG2::NoteLiteralDialog() {
    asm volatile("movb $1, %0\n\tret"
                 : "=m"(static_cast<volatile ::nfs::frontend::DialogDescriptor&>(::nfs::frontend::OwnedDialogSession::Published()).literalDialog)
                 :: "memory");
}

// 0x0078DEC0, 120 bytes. CWebOfferUG2::StartHTTP in the reference map. A
// dialog held at +0x73C is dismissed; the text at +0x40 of the argument
// (the sum itself null-checked, `add eax,0x40; je`) is localized when it
// reads "0x...", and a new dialog is posted on the owner at +0x10 of
// +0x738 (0x00598A30, style 0x00890978, kind 1, hashes 0x1A294DAD and
// 0x0EB0FFE1) and kept at +0x73C. A text that was not localized also calls
// 0x0056C750. Thiscall, `ret 0x4`.
void NFS_THISCALL StartHttp_78dec0(void* self, char* offer) {
    auto* const webOffer = static_cast<::nfs::net::CWebOfferUG2*>(self);
    void* const dialog = webOffer->field_73c;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
    }
    const unsigned address = reinterpret_cast<unsigned>(offer) + 0x40u;
    const char* text = reinterpret_cast<const char*>(address);
    bool localized = false;
    if (address != 0u && IsIdText_78dec0(text)) {
        const int id = ::nfs::Named<ToLong78dec0Fn>(&::nfs::str::ToLong)(text);
        localized = true;
        text = ::nfs::frontend::language::LookupText(id);
    }
    webOffer->field_73c = ::nfs::CodeAt<Post78dec0Fn>(0x00598a30u)(
        At<void*>(At<void*>(self, 0x738), 0x10),
        reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1, 0x1a294dadu,
        0x0eb0ffe1u, text);
    if (!localized) {
        CWebOfferUG2::NoteLiteralDialog();
    }
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0078E030, 84 bytes (CWebOfferUG2::Finished, vtable 0x0089B230 slot
// 18). Dismisses the dialog at +0x73C (0x0056C6E0, cdecl) and shuts the
// offer at +4 (0x008428E0, cdecl), clearing each slot, then tells the
// listener at +0x738 through its slot +4 (thiscall, four words:
// 0xB19BA115, 0, the argument, 0). Thiscall, `ret 0x4`; the listener's
// eax passes through.
using Plain78e030Fn = void(void* object);
using Shut78e030Fn = int(void* object);
using Notify78e030Fn = int NFS_THISCALL(void* self, unsigned message,
                                        int first, int value, int last);

int NFS_THISCALL Finished_78e030(void* self, int value) {
    auto* const webOffer = static_cast<::nfs::net::CWebOfferUG2*>(self);
    void* const dialog = webOffer->field_73c;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        webOffer->field_73c = nullptr;
    }
    void* const offer = webOffer->field_4;
    if (offer != nullptr) {
        ::nfs::Named<Shut78e030Fn>(&::nfs::net::Shut_8428e0)(offer);
        webOffer->field_4 = nullptr;
    }
    void* const listener = At<void*>(self, 0x738);
    return Slot<Notify78e030Fn>(listener, 0x4)(listener, 0xb19ba115u, 0,
                                               value, 0);
}

}  // namespace nfs::net

namespace nfs::net {
namespace {// 0x00598390: cdecl, one word.
using Live78e090Fn = int(void* dialog);
// 0x00599050: cdecl, three words (row, text, a byte).
using Row78e090Fn = void(int row, const char* text, bool plain);

}  // namespace

// 0x0078E090, 196 bytes. CWebOfferUG2::PopulateAlertDialog in the
// reference map. With a live dialog at +0x73C (0x00598390), each of the
// four 0x2D-byte texts from +0x67D that is not empty is taken, localized
// when it reads "0x..."; at most three go to the dialog's rows
// (0x00599050 with row, text and whether it was NOT localized), and +0x740
// is set. Thiscall, `ret`.
void NFS_THISCALL PopulateAlert_78e090(void* self) {
    auto* const webOffer = static_cast<::nfs::net::CWebOfferUG2*>(self);
    void* const dialog = webOffer->field_73c;
    if (dialog == nullptr ||
        ::nfs::frontend::OwnedDialogSession::ResolveAs<Live78e090Fn>(dialog) == 0) {
        return;
    }
    unsigned char localized[4];
    const char* texts[4];
    int count = 0;
    const char* entry = static_cast<const char*>(self) + 0x67d;
    for (int index = 0; index < 4; ++index, entry += 0x2d) {
        if (entry[0] == 0) {
            continue;
        }
        const char* text;
        if (entry != nullptr && IsIdText_78dec0(entry)) {
            const int id = ::nfs::Named<ToLong78dec0Fn>(&::nfs::str::ToLong)(entry);
            localized[count] = 1u;
            text = ::nfs::frontend::language::LookupText(id);
        } else {
            localized[count] = 0u;
            text = entry;
        }
        texts[count] = text;
        ++count;
    }
    if (count > 3) {
        count = 3;
    }
    for (int row = 0; row < count; ++row) {
        ::nfs::CodeAt<Row78e090Fn>(0x00599050u)(row, texts[row],
                                                localized[row] == 0u);
    }
    webOffer->field_740 = 1u;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078dec0, nfs::net::StartHttp_78dec0);
NFS_DIAGNOSTIC_CODE(0x0078dec0, nfs::net::StartHttp_78dec0);
NFS_BIND_CODE(0x0078e030, nfs::net::Finished_78e030);
NFS_DIAGNOSTIC_CODE(0x0078e030, nfs::net::Finished_78e030);
NFS_BIND_CODE(0x0078e090, nfs::net::PopulateAlert_78e090);
NFS_DIAGNOSTIC_CODE(0x0078e090, nfs::net::PopulateAlert_78e090);

NFS_BIND_CODE(0x0056c750, nfs::net::CWebOfferUG2::NoteLiteralDialog);
NFS_DIAGNOSTIC_CODE(0x0056c750, nfs::net::CWebOfferUG2::NoteLiteralDialog);

NFS_BIND_CODE(0x005122a0, nfs::net::CWebOfferUG2::StartPromo);
NFS_DIAGNOSTIC_CODE(0x005122a0, nfs::net::CWebOfferUG2::StartPromo);
NFS_BIND_CODE(0x005122b0, nfs::net::CWebOfferUG2::StartCredit);
NFS_DIAGNOSTIC_CODE(0x005122b0, nfs::net::CWebOfferUG2::StartCredit);
NFS_BIND_CODE(0x005122e0, nfs::net::CWebOfferUG2::EndPromo);
NFS_DIAGNOSTIC_CODE(0x005122e0, nfs::net::CWebOfferUG2::EndPromo);
NFS_BIND_CODE(0x005122f0, nfs::net::CWebOfferUG2::EndCredit);
NFS_DIAGNOSTIC_CODE(0x005122f0, nfs::net::CWebOfferUG2::EndCredit);
