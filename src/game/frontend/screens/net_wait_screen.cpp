#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/online_connection_flow.h"
#include "game/frontend/screens/net_wait_screen.h"
#include "game/net/transport/socket_subsystem.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
bool NFS_THISCALL StartServer_741e20(void* server, unsigned member);
}
namespace nfs::frontend {
int NFS_THISCALL HasValue_466bf0(const void* value);
char* NFS_THISCALL GetEditedString_586550(void* screen);
void NFS_THISCALL StoreName_56e380(void* record, const char* text);
template<unsigned Set, unsigned Clear> void NFS_THISCALL CopyName(void* record, const char* text);
void NFS_THISCALL CopyToGlobal_56e480(void* record, const char* text);
void* NFS_THISCALL MemberFor_56e320(void* record);

void* PostText_5985c0(unsigned package, unsigned name, unsigned kind, unsigned key, ...);
void* PostLocalisedText_598a60(void* package, void* name, void* kind,
                              void* first, void* second, unsigned key, ...);

namespace {
enum class Message : unsigned {
    Enter = 0xda5b8712u,
    Tick = 0xc98356bau,
    Leave = 0xc9d30688u,
    Dismiss = 0x911ab364u
};
constexpr unsigned kAccept = 0x417b2601u;
constexpr unsigned kDismiss = 0x911ab364u;
constexpr unsigned kStartFailed = 0xa8cd6fd3u;
constexpr unsigned kWaiting = 0xb13d6a9bu;
constexpr auto kAddressQuery = static_cast<unsigned>(net::SocketQuery::Address);

struct SettingsPrefix {
    unsigned char reserved00[0x134];
    unsigned char names[0x3e];
    unsigned char waitForServer;
};
static_assert(offsetof(SettingsPrefix, names) == 0x134);
static_assert(offsetof(SettingsPrefix, waitForServer) == 0x172);

SettingsPrefix* CurrentSettings() {
    return *reinterpret_cast<SettingsPrefix* volatile*>(NFS_AT(bss_0091CF90));
}
int CurrentTicks() {
    return *reinterpret_cast<const volatile int*>(NFS_AT(publishedWallClockTicks));
}
long double TickScale() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedQuarterMillisecond));
}
long double Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
using StoreName = void NFS_THISCALL(void* record, const char* text);
void CaptureName(NetWaitScreen* screen, StoreName* store) {
    // The destination is held before GetEditedString can change settings.
    void* const names = CurrentSettings()->names;
    const char* const text = GetEditedString_586550(screen);
    store(names, text);
}

#define WAIT_FRAME __attribute__((noipa, optimize("no-omit-frame-pointer")))
#define WAIT_CLOBBERS "eax", "ecx", "edx", "cc", "memory", \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

// Keep Close's word below Query's three words and AddressText's one word.
// The record is captured after Close, but before either address callback.
WAIT_FRAME void CloseAndPublishAddress(NetWaitScreen* screen) {
    volatile unsigned frame = 0;
    asm volatile(
        "pushl 0x30(%%esi)\n\tmovb $1, 0x38(%%esi)\n\tcall %P[close]\n\t"
        "pushl $0\n\tmovl $0, 0x30(%%esi)\n\tmovl %[settings], %%edi\n\t"
        "pushl $0\n\tpushl %[queryKey]\n\taddl $0x134, %%edi\n\tcall %P[query]\n\t"
        "pushl %%eax\n\tcall %P[text]\n\taddl $20, %%esp\n\t"
        "pushl %%eax\n\tmovl %%edi, %%ecx\n\tcall %P[store]\n\tmovl $0, 0x34(%%esi)"
        : : "S"(screen), [settings] "m"(*reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90))),
            [queryKey] "i"(kAddressQuery), [close] "i"(&::nfs::frontend::owned_dialog_entries::Dismiss),
            [query] "i"(&net::SocketSubsystem::Query), [text] "i"(&net::IPv4SocketAddress::FormatHostWord),
            [store] "i"(&CopyToGlobal_56e480), [frame] "m"(frame)
        : "edi", WAIT_CLOBBERS);
}

// The first two poster words are pending before deadline publication. The
// package is read afterwards and the returned dialog is published by the caller.
WAIT_FRAME void* PostDeadline(NetWaitScreen* screen, int deadline) {
    volatile unsigned frame = 0;
    void* dialog;
    asm volatile(
        "pushl %[waiting]\n\tpushl $1\n\tmovl %%edi, 0x34(%%esi)\n\t"
        "movl 0x10(%%esi), %%eax\n\tpushl %[empty]\n\tpushl %%eax\n\t"
        "call %P[post]\n\taddl $16, %%esp"
        : "=a"(dialog)
        : "S"(screen), "D"(deadline), [waiting] "i"(kWaiting),
          [empty] "i"(&::nfs::copy::raw::sharedZeroSentinel[0]),
          [post] "i"(&PostText_5985c0), [frame] "m"(frame)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return dialog;
}
#undef WAIT_CLOBBERS
#undef WAIT_FRAME
} // namespace

void NetWaitScreen::PopScreen() {
    void* const manager = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    ::nfs::frontend::ScreenPackageStack::Pop(manager, 1);
}

void NetWaitScreen::FinishWaiting() {
    PopScreen();
    // Pop may replace the screen's package; the native reads it afterwards.
    const char* const currentPackage = static_cast<volatile NetWaitScreen*>(this)->package;
    connection_flow_entries::Create(const_cast<char*>(currentPackage));
}

void NetWaitScreen::CaptureConnectionNames() {
    CaptureName(this, &StoreName_56e380);
    CaptureName(this, &CopyName<0xc0u, 0x84u>);
    CaptureName(this, &CopyName<0xd4u, 0x98u>);
}

void NetWaitScreen::ArmDeadline() {
    const long double seconds = static_cast<long double>(CurrentTicks()) * TickScale() +
                                Constant(NFS_AT(earlySharedFloatFive));
    const long double ticks = seconds * Constant(NFS_AT(sharedFloat4000)) +
                              Constant(NFS_AT(sharedGeneralHalf));
    const int deadline = math::IntegerConversion::ToInt32(ticks);
    void* const dialog = PostDeadline(this, deadline);
    static_cast<volatile NetWaitScreen*>(this)->waitDialog = dialog;
}

void NetWaitScreen::Enter() {
    CaptureConnectionNames();
    auto* const settings = CurrentSettings();
    if (static_cast<volatile SettingsPrefix*>(settings)->waitForServer != 1) {
        FinishWaiting();
        return;
    }
    void* const member = MemberFor_56e320(settings->names);
    if (!net::StartServer_741e20(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)),
                                reinterpret_cast<unsigned>(member))) {
        const char* const heldPackage = static_cast<volatile NetWaitScreen*>(this)->package;
        PostLocalisedText_598a60(const_cast<char*>(heldPackage),
            reinterpret_cast<void*>(NFS_AT(sharedZeroSentinel)), reinterpret_cast<void*>(1u),
            reinterpret_cast<void*>(kAccept), reinterpret_cast<void*>(kDismiss), kStartFailed);
        return;
    }
    ArmDeadline();
}

void NetWaitScreen::Tick() {
    auto* const state = static_cast<volatile NetWaitScreen*>(this);
    if (state->closed != 0 || HasValue_466bf0(&deadlineTicks) == 0) return;
    const long double expires = static_cast<long double>(state->deadlineTicks) * TickScale();
    const long double now = static_cast<long double>(CurrentTicks()) * TickScale();
    if (!(now > expires)) return;
    CloseAndPublishAddress(this);
    FinishWaiting();
}

void NFS_THISCALL NetWaitScreen::Notify(NetWaitScreen* screen, unsigned message,
                                      unsigned, unsigned, unsigned) {
    switch (static_cast<Message>(message)) {
    case Message::Enter: screen->Enter(); break;
    case Message::Tick: screen->Tick(); break;
    case Message::Leave:
    case Message::Dismiss: PopScreen(); break;
    }
}

} // namespace nfs::frontend
NFS_BIND_CODE(0x00559090, nfs::frontend::NetWaitScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x00559090, nfs::frontend::NetWaitScreen::Notify);
