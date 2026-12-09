#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/link/reporting_runtime.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Escape_59b2a0(void* self);
void* NFS_THISCALL SlotAt8_78bbe0(void* self);
}
namespace nfs::net {
void NFS_THISCALL LockedClear_790a60(void* self);
void* OnceObject_793910();
}
namespace nfs::race {
void* NFS_THISCALL LoadNames_735fd0(void* self, const void* source);
}
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}

namespace nfs::frontend {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(address);
}

unsigned char* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}


using BoxFn = void(const char* screen, const char* title, int kind,
                   unsigned first, unsigned second, unsigned third,
                   const void* body);

using SingletonFn = void*();

using PassWordFn = void NFS_THISCALL(void* self, void* word);

using ScreenFn = void NFS_THISCALL(void* self);

using SlotFn = void* NFS_THISCALL(void* self);

using CopyFn = char*(char* destination, const char* source);

using LoadNamesFn = void* NFS_THISCALL(void* self, const void* source);

using LockedClearFn = void NFS_THISCALL(void* self);


constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);
constexpr auto kShell = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kCareer = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kSession = NFS_DATA_LOCATION(onlineManagerStorage);
constexpr auto kSessionWord = NFS_DATA_LOCATION(onlineManagerStorage, 0xc0);

constexpr unsigned kCancelled = 0x417b2601u;
constexpr unsigned kNoBody = 0xd828e52cu;

void ShowBox(const char* screen, unsigned key) {
    ::nfs::CodeAt<BoxFn>(0x00598970u)(
        screen, Text(NFS_LOCATION_ADDRESS(kEmpty)), 1, kCancelled, kNoBody, kNoBody,
        reinterpret_cast<const void*>(
            ::nfs::frontend::FindOrFallback(key)));
}

}

void OnlineGameRoomScreen::HandleSessionEvent(volatile unsigned* codeCell) {
    const int code = static_cast<int>(*codeCell);
    void* screen = nullptr;

    switch (code) {
    case 0: {
        screen = reinterpret_cast<void*>(codeCell[2]);
        ShowBox(At<const char*>(screen, 0x10), 0x4b5c9721u);
        ::nfs::CodeAt<PassWordFn>(0x00791540u)(
            ::nfs::Named<SingletonFn>(&::nfs::net::OnceObject_793910)(),
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kEmpty)));
        break;
    }
    case 1:
        screen = reinterpret_cast<void*>(codeCell[2]);
        At<unsigned char>(screen, 0x11a1) = 1u;
        break;
    case 2:
        break;
    case 3:
        ::nfs::Named<LockedClearFn>(&::nfs::net::LockedClear_790a60)(
            ::nfs::net::ReportingRuntime::Global());
        screen = reinterpret_cast<void*>(codeCell[2]);
        ShowBox(At<const char*>(screen, 0x10), 0x7d162708u);
        RememberDialogReply(kNoBody);
        ::nfs::Named<ScreenFn>(&::nfs::frontend::Escape_59b2a0)(screen);
        break;
    case 4: {
        screen = reinterpret_cast<void*>(codeCell[2]);
        ::nfs::Named<ScreenFn>(&::nfs::frontend::Escape_59b2a0)(screen);
        void* const lobby = ::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt8_78bbe0)(
            ::nfs::net::RosterOwnerPrefix::Instance());

        unsigned names[0x10];
        ::nfs::FillWords(names, 0u, 0x10u);
        char* slot = reinterpret_cast<char*>(names);
        const char* record = reinterpret_cast<const char*>(
            Byte(lobby, 0x218));
        for (int index = 0; index < At<int>(lobby, 0x20c); ++index) {
            ::nfs::CodeAt<CopyFn>(0x00460c70u)(slot, record);
            record += 0x8c;
            slot += 0x10;
        }
        ::nfs::Named<LoadNamesFn>(&::nfs::race::LoadNames_735fd0)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kSession)), names);
        Global<unsigned>(NFS_LOCATION_ADDRESS(kSessionWord)) = At<unsigned>(lobby, 0x170);

        if (At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kCareer)), 0x13c) == 0u) {
            *reinterpret_cast<volatile unsigned char*>(codeCell) = 1u;
            ::nfs::CodeAt<PassWordFn>(0x0079a1d0u)(
                ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)(), const_cast<unsigned*>(codeCell));
        }
        screen = reinterpret_cast<void*>(codeCell[2]);
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_LOCATION_ADDRESS(kShell))),
            0x37c873afu, static_cast<const char*>(At<void*>(screen, 0x10)), -1, 0xff);
        break;
    }
    default:
        break;
    }

}

}
