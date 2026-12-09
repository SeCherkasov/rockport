#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/rap_sheet_login_screen.h"
#include "game/frontend/screens/rap_sheet_main_menu_screen.h"
#include "game/frontend/career/profile_statistics_publication.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
// Both own factory windows prove the same allocation credit and late public S4 policy.
template<class Screen, unsigned Size> struct MenuCreation {
    void* const volatile& setup;
    Screen* volatile storage = nullptr;
    Screen* result = nullptr;
    volatile bool armed = false;
    static void Construct(void* payload) {
        auto& c = *static_cast<MenuCreation*>(payload);
        auto* const storage = static_cast<Screen*>(::nfs::memory::runtime::Allocate(Size));
        c.storage = storage;
        c.armed = true; // Own native state0 includes a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup;
            c.result = Screen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<MenuCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

RapSheetLoginScreen* RapSheetLoginScreen::CreateBorrowed(void* const volatile& setup) {
    MenuCreation<RapSheetLoginScreen, 0x34> c{setup};
    platform::RunWithRuntimeCleanup(decltype(c)::Construct, decltype(c)::ReleaseUnfinished, &c);
    return c.result;
}
RapSheetMainMenuScreen* RapSheetMainMenuScreen::CreateBorrowed(void* const volatile& setup) {
    MenuCreation<RapSheetMainMenuScreen, 0x12c> c{setup};
    platform::RunWithRuntimeCleanup(decltype(c)::Construct, decltype(c)::ReleaseUnfinished, &c);
    return c.result;
}

struct RapSheetLoginScreen::Lifetime {
    RapSheetLoginScreen* self;
    void* setup;
    volatile bool armed = false;
    static void Initialize(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        c.self->base.Initialize(c.setup);
        auto* const fields = static_cast<volatile RapSheetLoginScreen*>(c.self);
        fields->base.table = NFS_AT(rdata_0089E58C, 0x28);
        // Native546540 reads held setup+8 before credit546543 and byte-clear546547.
        const unsigned mode = *reinterpret_cast<const volatile unsigned*>(
            static_cast<unsigned char*>(c.setup) + 8);
        c.armed = true;
        fields->messageFlag = 0;
        fields->mode = mode;
        if (mode == 2) c.self->PublishProfileName();
        c.armed = false;
    }
    static void ReleaseBase(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        if (c.armed) {
            c.armed = false;
            c.self->base.Destroy();
        }
    }
};
void RapSheetLoginScreen::PublishProfileName() {
    void* const world = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90));
    void* const profile = *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(world) + 0x10);
    const char* const package = static_cast<volatile RapSheetLoginScreen*>(this)->base.packageName;
    // Accepted56DB00 is the identity operation on profile; it has no other formal effect.
    FormatPackageText(const_cast<char*>(package), 0x03cc94d6u,
                  reinterpret_cast<const char*>(NFS_AT(rdata_0089D398)), profile);
}
RapSheetLoginScreen* NFS_THISCALL RapSheetLoginScreen::Construct(RapSheetLoginScreen* self, void* setup) {
    Lifetime c{self, setup};
    platform::RunWithRuntimeCleanup(Lifetime::Initialize, Lifetime::ReleaseBase, &c);
    return self;
}
void NFS_THISCALL RapSheetLoginScreen::DestroyEntry(RapSheetLoginScreen* self) {
    static_cast<volatile RapSheetLoginScreen*>(self)->base.table = NFS_AT(rdata_0089E58C, 0x28);
    self->base.Destroy();
}
RapSheetLoginScreen* RapSheetLoginScreen::DeleteFromFlags(
    RapSheetLoginScreen* self, const volatile unsigned char& flags) {
    DestroyEntry(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

struct RapSheetMainMenuScreen::Lifetime {
    RapSheetMainMenuScreen* self;
    void* setup;
    volatile bool armed = false;
    static void Initialize(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        c.self->base.Initialize(c.setup);
        c.armed = true; // Own5465EB credit precedes derived table and page stores.
        auto* const fields = static_cast<volatile RapSheetMainMenuScreen*>(c.self);
        fields->base.table = NFS_AT(rdata_0089E58C, 0x34);
        fields->pendingPage = 0;
        fields->selectedPage = 0;
        ProfileStatisticsPublication{&fields->base.package}.PublishCareer(false);
        c.armed = false;
    }
    static void ReleaseBase(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        if (c.armed) {
            c.armed = false;
            c.self->base.Destroy();
        }
    }
};
RapSheetMainMenuScreen* NFS_THISCALL RapSheetMainMenuScreen::Construct(
    RapSheetMainMenuScreen* self, void* setup) {
    Lifetime c{self, setup};
    platform::RunWithRuntimeCleanup(Lifetime::Initialize, Lifetime::ReleaseBase, &c);
    return self;
}
void NFS_THISCALL RapSheetMainMenuScreen::DestroyEntry(RapSheetMainMenuScreen* self) {
    static_cast<volatile RapSheetMainMenuScreen*>(self)->base.table = NFS_AT(rdata_0089E58C, 0x34);
    self->base.Destroy();
}
RapSheetMainMenuScreen* RapSheetMainMenuScreen::DeleteFromFlags(
    RapSheetMainMenuScreen* self, const volatile unsigned char& flags) {
    DestroyEntry(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

// Own factories570F60/570FC0: cdecl1/bareRET; pass the original public S4 cell.
#define MENU_CREATE(Screen) \
    Screen* Screen::Create(void*) { \
        asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
            :: "i"(&CreateBorrowed) : "memory"); \
    }
MENU_CREATE(RapSheetLoginScreen)
MENU_CREATE(RapSheetMainMenuScreen)
#undef MENU_CREATE
// Own deleting entries546590/546620: held self, post-destruction S4 BYTE, RET4.
#define MENU_DELETE(Screen) \
    Screen* NFS_THISCALL Screen::Delete(Screen*, unsigned) { \
        asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
            "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" \
            :: "i"(&DeleteFromFlags) : "memory"); \
    }
MENU_DELETE(RapSheetLoginScreen)
MENU_DELETE(RapSheetMainMenuScreen)
#undef MENU_DELETE
}  // namespace nfs::frontend

#define MENU_ENTRY(address, Screen, Name) \
    NFS_BIND_CODE(address, nfs::frontend::Screen::Name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::Screen::Name)
MENU_ENTRY(0x00570f60, RapSheetLoginScreen, Create);
MENU_ENTRY(0x00546510, RapSheetLoginScreen, Construct);
MENU_ENTRY(0x005465b0, RapSheetLoginScreen, DestroyEntry);
MENU_ENTRY(0x00546590, RapSheetLoginScreen, Delete);
MENU_ENTRY(0x00570fc0, RapSheetMainMenuScreen, Create);
MENU_ENTRY(0x005465c0, RapSheetMainMenuScreen, Construct);
MENU_ENTRY(0x00546640, RapSheetMainMenuScreen, DestroyEntry);
MENU_ENTRY(0x00546620, RapSheetMainMenuScreen, Delete);
#undef MENU_ENTRY
