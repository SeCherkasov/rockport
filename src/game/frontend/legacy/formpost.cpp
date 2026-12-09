#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/cwebofferug2.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

}  // namespace nfs::frontend
namespace nfs::str {
}  // namespace nfs::str



// 0x00791880, 356 bytes. thiscall, `ret 0x4` at 0x007919E1: `this` in ecx
// (`mov ebp,ecx` at 0x0079188A) and one stack argument, the filled-in form.
// It stands in slot 1 of the vtable at 0x0089B230, which is the table the
// constructor at 0x00512270 writes (frontend/trackmap.cpp), and nothing calls
// it by address.
//
// The 0x518 bytes of the form are copied into self+0x218 with the original's
// own `rep movsd` of 0x146 words, the mark at self+0x740 is cleared, and any
// box still standing -- the pointer at self+0x73C -- is released by 0x0056C6E0.
// The pointer is not cleared behind the release: when the count below comes
// out above three the original reads that same word again at 0x007919C0.
//
// Four bytes of the form, at +0x465 and every 0x2D after it, say which buttons
// the box gets. Each one that is set contributes 0x0EB0FFE0 with a running
// number in its low bits, and the number advances only when a button is taken.
//
// The caption is the form's text at +0x60 when it does not begin '0x', and
// otherwise what 0x0056BC10 finds for the number that text spells.
//
// The count of buttons -- nought to three -- chooses which of four boxes to
// raise, through the jump table at 0x007919E4 (0x00791918, 0x00791937,
// 0x0079195A, 0x00791987, read out of the image). Four buttons raise none, and
// the box pointer keeps whatever it held. Each box takes the screen at
// [self+0x738]+0x10 and 0x00890978 as its style; the buttons fill the key
// slots, and the two-button form passes its second key twice, as the original
// does.
//
// Last, a box that is standing and a caption that did not come from the table
// ask 0x0056C750; then 0x0078E090 finishes on the object, and what it leaves
// in eax is what this body leaves as well.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x0056C6E0 -- cdecl, one word, bare `ret`.
using ReleaseFn = void(void* box);
// 0x00460F80 -- bStrToLong. cdecl, one word, bare `ret`.
using ToLongFn = unsigned(const char* text);
// 0x0056BC10 -- HashTable_FindOrFallback. cdecl, one word, bare `ret`.
// 0x00598590 -- cdecl, four words, bare `ret`.
using BoxFn = void*(const char* screen, const char* style, int one,
                    const char* caption);
// 0x00598A30 -- cdecl, six words, bare `ret`.
using BoxOneFn = void*(const char* screen, const char* style, int one,
                       unsigned first, unsigned second, const char* caption);
// 0x00598BB0 -- cdecl, ten words, bare `ret`.
using BoxTwoFn = void*(const char* screen, const char* style, int one,
                       unsigned fourth, unsigned fifth, unsigned sixth,
                       unsigned seventh, unsigned eighth, unsigned ninth,
                       const char* caption);
// 0x00598F50 -- cdecl, twelve words, bare `ret`.
using BoxThreeFn = void*(const char* screen, const char* style, int one,
                         unsigned fourth, unsigned fifth, unsigned sixth,
                         unsigned seventh, unsigned eighth, unsigned ninth,
                         unsigned tenth, unsigned eleventh,
                         const char* caption);
// 0x0078E090 -- thiscall, no stack words, bare `ret`.
using FinishFn = int NFS_THISCALL(void* self);

constexpr auto kStyle = NFS_DATA_LOCATION(sharedZeroSentinel);
constexpr unsigned kButtonBase = 0x0eb0ffe0u;

}  // namespace

int NFS_THISCALL PostForm_791880(void* self, void* form) {
    auto* const webOffer = static_cast<::nfs::net::CWebOfferUG2*>(self);
    void* const standing = webOffer->field_73c;
    webOffer->field_740 = 0u;
    ::nfs::CopyWords(Offset(self, 0x218), form, 0x146u);
    if (standing != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(standing);
    }

    unsigned buttons[4];
    unsigned count = 0u;
    unsigned number = 1u;
    unsigned char* mark = Offset(form, 0x465);
    for (int round = 0; round < 4; ++round) {
        if (*mark != 0u) {
            buttons[count] = number | kButtonBase;
            ++count;
            ++number;
        }
        mark += 0x2d;
    }

    const char* caption = reinterpret_cast<const char*>(Offset(form, 0x60));
    bool fromTable = false;
    if (caption[0] == '0' && caption[1] == 'x') {
        const unsigned key = ::nfs::CodeAt<ToLongFn>(0x00460f80u)(caption);
        fromTable = true;
        caption = ::nfs::frontend::language::LookupText(key);
    }

    const char* const screen =
        At<const char*>(At<void*>(self, 0x738), 0x10);
    const char* const style = reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kStyle));
    switch (count) {
        case 0:
            webOffer->field_73c =
                ::nfs::CodeAt<BoxFn>(0x00598590u)(screen, style, 1, caption);
            break;
        case 1:
            webOffer->field_73c = ::nfs::CodeAt<BoxOneFn>(0x00598a30u)(
                screen, style, 1, 0u, buttons[0], caption);
            break;
        case 2:
            webOffer->field_73c = ::nfs::CodeAt<BoxTwoFn>(0x00598bb0u)(
                screen, style, 1, 0u, 0u, buttons[0], buttons[1], buttons[1],
                0u, caption);
            break;
        case 3:
            webOffer->field_73c = ::nfs::CodeAt<BoxThreeFn>(0x00598f50u)(
                screen, style, 1, 0u, 0u, 0u, buttons[0], buttons[1],
                buttons[2], 0u, 0u, caption);
            break;
        default:
            break;
    }

    if (webOffer->field_73c != nullptr && !fromTable) {
        net::CWebOfferUG2::NoteLiteralDialog();
    }
    return ::nfs::CodeAt<FinishFn>(0x0078e090u)(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00791880, nfs::frontend::PostForm_791880);
NFS_DIAGNOSTIC_CODE(0x00791880, nfs::frontend::PostForm_791880);
