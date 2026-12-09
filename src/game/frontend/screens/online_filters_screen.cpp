#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/online_filters_screen.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_593920(void*, void*);
void NFS_THISCALL UIWidgetMenu_NotificationMessage(void*, unsigned, void*, unsigned, unsigned);
void NFS_THISCALL SelectIndexAndUpdateArrows_5a5ea0(void*, unsigned);
void NFS_THISCALL SetIfZero_7412a0(void*);
void NFS_THISCALL ResetRows_513aa0(void*);
void NFS_THISCALL Restart_513b00(void*);

}
namespace nfs::net {
void NFS_THISCALL TearDownPeerSession_79e610(void*, int);
}
namespace nfs::frontend {
namespace {
template <class T>
volatile T& Global(unsigned at) {
    return *reinterpret_cast<volatile T*>(at);
}
template <class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
#define FILTER_PUSH(x) "pushl " x "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define FILTER_ADD(x) "addl $" x ", %%esp\n\t.cfi_adjust_cfa_offset -" x "\n\t"
}

struct OnlineFiltersScreen::Construction {
    OnlineFiltersScreen* screen;
    volatile unsigned* argumentCell;
    void* setup;
    volatile unsigned baseCredit = 0, rowCredit = 0;
    unsigned rowCleanup = 0;
};

struct OnlineFiltersScreen::Row {
    unsigned table, cleanup;
};

struct OnlineFiltersScreen::Creation {
    const volatile unsigned* argumentCell;
    void* volatile allocation = nullptr;
    OnlineFiltersScreen* volatile result = nullptr;
    volatile bool credit = false;
};

struct OnlineFiltersScreen::Destruction {
    OnlineFiltersScreen* screen;
    volatile bool baseCredit = true;
};

struct OnlineFiltersScreen::Tail {
    void* engine;
    unsigned pending;
};

void OnlineFiltersScreen::ReleaseConstruction(void* p) {
    auto& s = *static_cast<Construction*>(p);
    if (s.rowCredit) {
        s.rowCredit = 0;
        platform::RunWithRuntimeCleanup([](void* p) {
            auto& s = *static_cast<Construction*>(p);
            ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*s.argumentCell));
        }, [](void* p) {
            auto& s = *static_cast<Construction*>(p);
            if (s.baseCredit) {
                s.baseCredit = 0;
                reinterpret_cast<UIWidgetMenu*>(s.screen)->Destroy();
            }
        }, &s);
    }
    if (s.baseCredit) {
        s.baseCredit = 0;
        reinterpret_cast<UIWidgetMenu*>(s.screen)->Destroy();
    }
}

void OnlineFiltersScreen::ResetSession() {
    asm volatile(FILTER_PUSH("$1") "call %P[get]\n\t"
        "movl %%eax, %%ecx\n\t"
        "call %P[tear]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "movl $" NFS_ASM_AT(onlineManagerStorage, +0x0, 0x009b0fa0) ", %%ecx\n\t"
        "call %P[set]\n\t"
        "ret"
        : : [get] "i"(&::nfs::net::LobbyCore::Global),
            [tear] "i"(&nfs::net::TearDownPeerSession_79e610),
            [set] "i"(&SetIfZero_7412a0)
        : "memory");
}

void OnlineFiltersScreen::AppendRow(Construction*, void*) {
    static_assert(offsetof(Construction, rowCredit) == 16);
    // Transfer the row credit only after both native packet words are pending.
    asm volatile("movl 4(%%esp), %%edx\n\t"
        "movl (%%edx), %%ecx\n\t"
        "movl 8(%%esp), %%eax\n\t"
        FILTER_PUSH("$1")
        FILTER_PUSH("%%eax")
        "movl $0, 16(%%edx)\n\t"
        "call " NFS_ASM_CODE(5801328) "\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret" : : : "memory");
}

void OnlineFiltersScreen::AddRow(Construction& s, const Row& row) {
    s.rowCleanup = row.cleanup;
    void* const raw = ::nfs::memory::runtime::Allocate(0x5c);
    // Native S+4 is reused by every row EH funclet.
    *s.argumentCell = reinterpret_cast<unsigned>(raw);
    s.rowCredit = 1;
    if (raw) {
        static_cast<FEToggleWidget*>(raw)->Initialize(1);
        Field<unsigned>(raw, 0) = row.table;
        Field<unsigned>(raw, 0x1c) = 0xc36b0000u;
    }
    AppendRow(&s, raw);
}

void OnlineFiltersScreen::ConstructStorage(void* p) {
    auto& s = *static_cast<Construction*>(p);
    auto* const screen = s.screen;
    Construct_593920(screen, s.setup);
    s.baseCredit = 1;
    screen->base.table = NFS_AT(rdata_0089E134);
    screen->dialog = nullptr;
    if (Global<int>(NFS_AT(onlineManagerStorage)) != 1) {
        ResetSession();
    }
    void* const options = NFS_OBJ(bss_0091CF90, .field_00);
    Global<unsigned>(NFS_AT(bss_0091CBE0, 4)) = 11;
    Global<unsigned>(NFS_AT(bss_0091CBE0, 12)) = 2;
    Global<unsigned>(NFS_AT(bss_0091CBE0, 16)) = 2;
    Global<unsigned>(NFS_AT(bss_0091CBE0, 8)) = (Field<unsigned>(options, 0x12c) & 64) ? 1 : 2;
    const Row rows[] = {
        {NFS_AT(rdata_0089CAA0, 0x90), NFS_AT(rdata_0089E120)},
        {NFS_AT(rdata_0089CAA0, 0x54), NFS_AT(rdata_0089E10C)},
        {NFS_AT(rdata_0089CAA0, 0xcc), NFS_AT(rdata_0089E0F0)},
        {NFS_AT(rdata_0089CAA0, 0x108), NFS_AT(rdata_0089E0D0)}
    };
    if (!(Field<unsigned>(options, 0x12c) & 64)) {
        AddRow(s, rows[0]);
    }
    for (unsigned i = 1; i != 4; ++i) {
        AddRow(s, rows[i]);
    }
    SelectIndexAndUpdateArrows_5a5ea0(screen, 0);
    s.baseCredit = 0;
}

OnlineFiltersScreen* OnlineFiltersScreen::ConstructArguments(OnlineFiltersScreen* screen,
                                                             volatile unsigned* args) {
    Construction s{screen, args, reinterpret_cast<void*>(*args)};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &s);
    return s.screen;
}

OnlineFiltersScreen* NFS_THISCALL OnlineFiltersScreen::Initialize(OnlineFiltersScreen*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
        FILTER_PUSH("%%eax")
        FILTER_PUSH("%%ecx")
        "call %P[body]\n\t"
        FILTER_ADD("8") "ret $4" : : [body] "i"(&ConstructArguments) : "memory");
}

void OnlineFiltersScreen::ReleaseDestruction(void* p) {
    auto& s = *static_cast<Destruction*>(p);
    if (s.baseCredit) {
        s.baseCredit = false;
        reinterpret_cast<UIWidgetMenu*>(s.screen)->Destroy();
    }
}

void OnlineFiltersScreen::DestroyStorage(void* p) {
    auto& s = *static_cast<Destruction*>(p);
    auto* const screen = s.screen;
    screen->base.table = NFS_AT(rdata_0089E134);
    void* const dialog = screen->dialog;
    if (dialog) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        screen->dialog = nullptr;
    }
    s.baseCredit = false;
    reinterpret_cast<UIWidgetMenu*>(screen)->Destroy();
}

void NFS_THISCALL OnlineFiltersScreen::Destroy(OnlineFiltersScreen* screen) {
    Destruction s{screen};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseDestruction, &s);
}

OnlineFiltersScreen* OnlineFiltersScreen::DeleteArguments(OnlineFiltersScreen* screen,
                                                          const volatile unsigned char* flags) {
    OnlineFiltersScreen* volatile held = screen;
    Destroy(held);
    if (*flags & 1) {
        CodeAt<void*(void*)>(0x652b00)(held);
    }
    return held;
}

OnlineFiltersScreen* NFS_THISCALL OnlineFiltersScreen::Delete(OnlineFiltersScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
        FILTER_PUSH("%%eax") FILTER_PUSH("%%ecx") "call %P[body]\n\t"
        FILTER_ADD("8") "ret $4" : : [body] "i"(&DeleteArguments) : "memory");
}

void OnlineFiltersScreen::ReturnToLobby() {
    // The flag precedes the pending three words; the name follows them.
    asm volatile("movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%eax\n\t"
        "cmpl $1, 388(%%eax)\n\t"
        FILTER_PUSH("$0")
        FILTER_PUSH("$0")
        FILTER_PUSH("$0")
        "jne 1f\n\t"
        ".cfi_remember_state\n\t"
        FILTER_PUSH(NFS_ASM_AT(data_008F32B4, +0x0, 0x008f32b4)) "jmp 2f\n\t"
        "1: .cfi_restore_state\n\t"
        FILTER_PUSH(NFS_ASM_AT(data_008F3280, +0x0, 0x008f3280)) "2: movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ", %%ecx\n\t"
        "call " "nfs_screen_stack_switch" "\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%eax\n\t"
        "movl $0, 388(%%eax)\n\t"
        "ret" : : : "memory");
}

void OnlineFiltersScreen::ToggleRows(OnlineFiltersScreen* screen) {
    void* const state = NFS_OBJ(bss_0091CF90, .field_00);
    if (Field<unsigned>(state, 0x12c) & 64) {
        return;
    }
    if (!screen->selectedEntry) {
        return;
    }
    void* const child = CodeAt<void* NFS_THISCALL(void*, int)>(0x588280)(screen, 1);
    if (screen->selectedEntry != child) {
        return;
    }
    if (Global<unsigned>(NFS_AT(bss_0091CBE0, 8)) == 0) {
        ResetRows_513aa0(screen);
    } else {
        Restart_513b00(screen);
    }
}

void OnlineFiltersScreen::Route(OnlineFiltersScreen* screen, volatile unsigned* args, Tail* tail) {
    struct Held {
        volatile unsigned message, second, third, fourth;
    } held{args[0], args[1], args[2], args[3]};
    tail->pending = 0;
    UIWidgetMenu_NotificationMessage(screen, held.message,
                                    reinterpret_cast<void*>(held.second), held.third, held.fourth);
    switch (held.message) {
    case 0x911ab364u:
        ReturnToLobby();
        return;
    case 0x406415e3u:
        Field<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x184) = 0;
        Field<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x180) = 3;
        // Reuse the original caller packet for the RET16 tail dispatcher.
        args[3] = 0;
        args[2] = 0;
        args[1] = 0;
        args[0] = NFS_AT(rdata_0089DC98);
        tail->engine = NFS_OBJ(publishedFrontendController);
        tail->pending = 1;
        return;
    case 0x9120409eu:
    case 0xb5971bf1u:
        ToggleRows(screen);
        return;
    default:
        return;
    }
}

void NFS_THISCALL OnlineFiltersScreen::Notify(OnlineFiltersScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("subl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset 8\n\t"
        "leal 12(%%esp), %%eax\n\t"
        "leal (%%esp), %%edx\n\t"
        FILTER_PUSH("%%edx") FILTER_PUSH("%%eax") FILTER_PUSH("%%ecx") "call %P[body]\n\t"
        FILTER_ADD("12") "movl (%%esp), %%ecx\n\t"
        "movl 4(%%esp), %%eax\n\t"
        FILTER_ADD("8") "testl %%eax, %%eax\n\t"
        "jnz 1f\n\t"
        "ret $16\n\t"
        "1: jmp " "nfs_screen_stack_switch" : : [body] "i"(&Route) : "memory");
}

void OnlineFiltersScreen::CreateStorage(void* p) {
    auto& s = *static_cast<Creation*>(p);
    s.allocation = ::nfs::memory::runtime::Allocate(0x128);
    s.credit = true;
    if (s.allocation) {
        s.result = Initialize(static_cast<OnlineFiltersScreen*>(s.allocation),
                              reinterpret_cast<void*>(*s.argumentCell));
    }
    s.credit = false;
}

void OnlineFiltersScreen::ReleaseCreation(void* p) {
    auto& s = *static_cast<Creation*>(p);
    if (s.credit) {
        s.credit = false;
        ::nfs::memory::runtime::Release(s.allocation);
    }
}

OnlineFiltersScreen* OnlineFiltersScreen::CreateArguments(const volatile unsigned* args) {
    Creation s{args};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &s);
    return s.result;
}

OnlineFiltersScreen* OnlineFiltersScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
        FILTER_PUSH("%%eax") "call %P[body]\n\t"
        FILTER_ADD("4") "ret" : : [body] "i"(&CreateArguments) : "memory");
}

NFS_BIND_CODE(0x0053dd80, OnlineFiltersScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x0053dd80, OnlineFiltersScreen::Initialize);

NFS_BIND_CODE(0x0053df40, OnlineFiltersScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0053df40, OnlineFiltersScreen::Destroy);

NFS_BIND_CODE(0x0054bb70, OnlineFiltersScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0054bb70, OnlineFiltersScreen::Delete);

NFS_BIND_CODE(0x0053dfb0, OnlineFiltersScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x0053dfb0, OnlineFiltersScreen::Notify);

NFS_BIND_CODE(0x0054bb10, OnlineFiltersScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0054bb10, OnlineFiltersScreen::Create);
}
