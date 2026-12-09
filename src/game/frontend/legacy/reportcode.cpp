#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend



// ReportCode, zFe.obj.

// One body of the 0x00508B10..0x00513BB1 stretch; the file keeps the name of
// the address it started at.
//
// 0x00508B10 is bound directly to StreamEntryRequests::LoadTextures in
// file/archives/stream_entry_requests.cpp. Its five words are the key array,
// count, completion callback, context and flag.
//
// 0x00513B50 is the code reporter every screen that fails reaches. It is cdecl
// with TWO stack words and a bare `ret` -- the head reads `[esp+0x8]`, the
// second one, as the code, and 0x0053F9C0 pushes the code and then the screen.
// It once stood in the tree declared thiscall with one, and the screen went to
// ecx while the code landed in the slot the body reads as the screen; the
// reading is recorded at 0x00513B50 in frontend/closescreen.cpp.
//
// Three message hashes and one fallback. -108 asks the global state object
// whether its +0xFC is set and answers nothing at all when it is not -- that
// is the only path out of this function that posts nothing, and it is a real
// refusal, not a switch arm: it returns without writing anything. -5 takes the
// second hash with no question asked. Anything else goes straight to the
// fallback, and so does a hash that the table does not hold: the `test eax,eax`
// after the first lookup joins the two paths into one.
//
// The poster is called with exactly seven words and the `add esp,0x1c` proves
// it -- 0x00598970 is variadic and takes the address of its eighth slot, but
// this call site gives it none.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0078C730: cdecl, nothing on the stack, the state object in eax.
using StateFn = void*();
// 0x0056BC10: cdecl, one word, its own `add esp,0x4` at both call sites.
// 0x00598970: cdecl and variadic; seven words here and no eighth.
using Emit7Fn = void*(void* screen, const void* name, int one, unsigned kind,
                      int first, int second, void* text);

}  // namespace

// 0x00513B50. Report a code against a screen.
//
// The refusal at the head is the only silent way out and it belongs to -108
// alone: `mov ecx,[eax+0xfc]; test ecx,ecx; je 0x513bb0` leaves through the
// epilogue without posting. -5 skips the question entirely, and every other
// code skips both and takes the fallback text.
//
// 0x00890978 is the name the poster files the message under; 0x417B2601 is the
// kind. Both are immediates in the original and neither is a hash of anything
// this body computes.
void ReportCode_513b50(void* screen, int code) {
    void* text = nullptr;

    if (code == -108) {
        void* const state = ::nfs::Named<StateFn>(&::nfs::frontend::SingletonAt9b4c08)();
        if (At<void*>(state, 0xfc) == nullptr) {
            return;
        }
        text = reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x501cdf6fu));
    } else if (code == -5) {
        text = reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x9a58e01cu));
    }

    if (text == nullptr) {
        text = reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x906b132au));
    }

    ::nfs::CodeAt<Emit7Fn>(0x00598970u)(
        screen, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, -1,
        -1, text);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00513b50, nfs::frontend::ReportCode_513b50);
NFS_DIAGNOSTIC_CODE(0x00513b50, nfs::frontend::ReportCode_513b50);
