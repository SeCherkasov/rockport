#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::frontend { void ReportCode_513b50(void*, int); }
namespace nfs::str { int FormatIgnoringSize(char*, int, const char*, ...); }
namespace nfs::frontend {
namespace {
template<class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using CloseDialogFn = void NFS_THISCALL(void* self, int value);
using FormatTextFn = int(char* destination, int size, const char* format, ...);

// These transport the witnessed final EAX without changing either provider's
// semantic declaration. Both native packets are cdecl, with caller cleanup.
unsigned __attribute__((naked, noipa)) ReportDialogRequestRaw(void*, int) {
    asm volatile("jmp %P0" : : "i"(&ReportCode_513b50));
}
unsigned __attribute__((naked, noipa)) PostDialogRequestRaw(
    void*, const char*, int, unsigned, unsigned, unsigned, const char*) {
    // Existing598970 boundary, exact seven words; no guessed provider type.
    asm volatile("jmp " NFS_ASM_CODE(5867888));
}
}  // namespace

// Whole178B53F850: first home unread, second is the code, thiscall2 RET8.
// The original's three rawDWORD reply paths are kept explicitly below.
unsigned NFS_THISCALL OnlinePlayerOptionsScreen::CompleteDialogRequest(
    OnlinePlayerOptionsScreen* self, unsigned, int code) {
    alignas(8) char buffer[0x80];
    ::nfs::CodeAt<CloseDialogFn>(0x0053f560u)(self, 0);
    buffer[0] = 0;
    ::nfs::FillWords(buffer + 1, 0, 0x1f);
    buffer[0x7d] = 0;
    buffer[0x7e] = 0;
    buffer[0x7f] = 0;
    if (code != 0) {
        if (self->field_f6 != 0 && code == -0x6c) {
            return 0xffffff94u;
        }
        return ReportDialogRequestRaw(At<void*>(self, 0x10), code);
    }
    const char* const format =
        ::nfs::frontend::language::LookupText(0xa4b092eeu);
    ::nfs::Named<FormatTextFn>(&::nfs::str::FormatIgnoringSize)(
        buffer, 0x80, format, reinterpret_cast<const char*>(NFS_AT(bss_0091C39C)));
    const unsigned raw = PostDialogRequestRaw(
        At<void*>(self, 0x10), reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1,
        0x417b2601u, 0x34dc1becu, 0x34dc1becu, buffer);
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
    // Preserve scratch storage through the native post and its late global store.
    asm volatile("" : : "m"(buffer));
    return raw;
}

unsigned OnlinePlayerOptionsScreen::CompleteDialogRequestCallback(
    void*, void* first, void* code, OnlinePlayerOptionsScreen* self) {
    return CompleteDialogRequest(self, reinterpret_cast<unsigned>(first),
        std::bit_cast<int>(reinterpret_cast<unsigned>(code)));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053f850, nfs::frontend::OnlinePlayerOptionsScreen::CompleteDialogRequest);
NFS_DIAGNOSTIC_CODE(0x0053f850, nfs::frontend::OnlinePlayerOptionsScreen::CompleteDialogRequest);
NFS_BIND_CODE(0x00544cc0, nfs::frontend::OnlinePlayerOptionsScreen::CompleteDialogRequestCallback);
NFS_DIAGNOSTIC_CODE(0x00544cc0, nfs::frontend::OnlinePlayerOptionsScreen::CompleteDialogRequestCallback);
