#include "game/frontend/screens/main_menu_screen.h"
#include "game/frontend/screens/language_select_screen.h"
#include "game/frontend/screens/postraceresultsscreen.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
// 00570600: hold the allocated block until the constructor's full reply returns.
struct MainMenuScreen::Creation {
    void* const volatile* originalSetup;
    MainMenuScreen* volatile allocation = nullptr;
    MainMenuScreen* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        auto* const object = static_cast<MainMenuScreen*>(memory::runtime::Allocate(0x14cu));
        state.allocation = object;
        asm volatile("" ::: "memory");
        state.allocationCredit = true;
        asm volatile("" ::: "memory");
        if (object != nullptr) {
            // Borrow the original S4 only after allocation and the null gate.
            void* const setup = *state.originalSetup;
            state.result = object->Initialize(setup);
        }
        asm volatile("" ::: "memory");
        state.allocationCredit = false;
    }

    static void Release(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::runtime::Release(state.allocation);
        }
    }
};

MainMenuScreen* MainMenuScreen::CreateBorrowed(void* const volatile* originalSetup) {
    Creation state{originalSetup};
    platform::RunWithRuntimeCleanup(Creation::Build, Creation::Release, &state);
    return state.result;
}

MainMenuScreen* MainMenuScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}

// 005a47c0: hold the allocated block until the constructor's full reply returns.
struct LanguageSelectScreen::Creation {
    void* const volatile* originalSetup;
    LanguageSelectScreen* volatile allocation = nullptr;
    LanguageSelectScreen* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        auto* const object = static_cast<LanguageSelectScreen*>(memory::runtime::Allocate(0x14cu));
        state.allocation = object;
        asm volatile("" ::: "memory");
        state.allocationCredit = true;
        asm volatile("" ::: "memory");
        if (object != nullptr) {
            // Borrow the original S4 only after allocation and the null gate.
            void* const setup = *state.originalSetup;
            state.result = object->Initialize(setup);
        }
        asm volatile("" ::: "memory");
        state.allocationCredit = false;
    }

    static void Release(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::runtime::Release(state.allocation);
        }
    }
};

LanguageSelectScreen* LanguageSelectScreen::CreateBorrowed(void* const volatile* originalSetup) {
    Creation state{originalSetup};
    platform::RunWithRuntimeCleanup(Creation::Build, Creation::Release, &state);
    return state.result;
}

LanguageSelectScreen* LanguageSelectScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}

// 005a8a90: hold the allocated block until the constructor's full reply returns.
struct PostRaceResultsScreen::Creation {
    void* const volatile* originalSetup;
    PostRaceResultsScreen* volatile allocation = nullptr;
    PostRaceResultsScreen* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        auto* const object = static_cast<PostRaceResultsScreen*>(memory::runtime::Allocate(0x200u));
        state.allocation = object;
        asm volatile("" ::: "memory");
        state.allocationCredit = true;
        asm volatile("" ::: "memory");
        if (object != nullptr) {
            // Borrow the original S4 only after allocation and the null gate.
            void* const setup = *state.originalSetup;
            state.result = object->Initialize(setup);
        }
        asm volatile("" ::: "memory");
        state.allocationCredit = false;
    }

    static void Release(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::runtime::Release(state.allocation);
        }
    }
};

PostRaceResultsScreen* PostRaceResultsScreen::CreateBorrowed(void* const volatile* originalSetup) {
    Creation state{originalSetup};
    platform::RunWithRuntimeCleanup(Creation::Build, Creation::Release, &state);
    return state.result;
}

PostRaceResultsScreen* PostRaceResultsScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00570600, nfs::frontend::MainMenuScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00570600, nfs::frontend::MainMenuScreen::Create);
NFS_BIND_CODE(0x005a47c0, nfs::frontend::LanguageSelectScreen::Create);
NFS_DIAGNOSTIC_CODE(0x005a47c0, nfs::frontend::LanguageSelectScreen::Create);
NFS_BIND_CODE(0x005a8a90, nfs::frontend::PostRaceResultsScreen::Create);
NFS_DIAGNOSTIC_CODE(0x005a8a90, nfs::frontend::PostRaceResultsScreen::Create);
