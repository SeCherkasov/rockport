#include "game/frontend/online/game_room_screen.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/screens/messenger_recipient_screen.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/messenger_overlay_screen.h"
#include "game/frontend/screens/online_race_menu.h"
#include "game/frontend/legacy/editgamedetails.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL ScrollNext_5a8c50(void* self);;
using ScrollNext_5a8c50Fn = unsigned char NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void* self);
void NFS_THISCALL UpdateScrollArrows_589870(void* self, int position, int span, int steps, int index);
}  // namespace nfs::frontend


// Apply, Construct, Destroy, Publish and others, zFe.obj.

namespace nfs::sweep22 {
void NFS_THISCALL Relayout_5926b0(void* self, unsigned char full);
}  // namespace nfs::sweep22

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
using SelfFn = void NFS_THISCALL(void* self);
// 0x005A8C50 answers in eax; the named seats drop it.
using Self5a8c50Fn = unsigned char NFS_THISCALL(void* self);
using SelfKeyFn = void NFS_THISCALL(void* self, unsigned key);            // 4

}  // namespace

// ---------------------------------------------------------------------
// 0x0054AD10 -- step the list at +0x30 and tell the screen about it, unless
// the byte at +0x117C says it is already gone.
// ---------------------------------------------------------------------
void NFS_THISCALL StepList_54ad10(void* self, int delta) {
    if (delta < 0) {
        ::nfs::Named<SelfFn>(&::nfs::frontend::DispatchEdgeCode_5a8cb0)(Bytes(self, 0x30));
    } else if (delta > 0) {
        ::nfs::Named<::nfs::frontend::ScrollNext_5a8c50Fn>(&::nfs::frontend::ScrollNext_5a8c50)(Bytes(self, 0x30));
    }

    void* current = At<void*>(self, 0x5c);
    if (current != nullptr) {
        ::nfs::CodeAt<SelfKeyFn>(0x00586760u)(current, 0x249db7b7u);
    }
    ::nfs::sweep22::Relayout_5926b0(Bytes(self, 0x30), 1);
    if (At<unsigned char>(self, 0x117c) == 0) {
        static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->UpdateSelectionLabel();
    }
}

}  // namespace nfs::sweep48

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0054AF60, 16 bytes. Publishes the pending count of the screen held at
// 0x0091CA78 (0x00539E90, thiscall, no stack words, tail jump) when there
// is one. Cdecl, `ret`.
void Publish_54af60() {
    void* const screen = NFS_OBJ(bss_0091CA78);
    if (screen != nullptr) {
        static_cast<OnlineGameRoomScreen*>(screen)->RefreshRaceCountdown();
    }
}

}  // namespace nfs::frontend

namespace nfs::sweep18 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

void* NFS_THISCALL Construct_54af70(void* self, void* argument) {
    return static_cast<::nfs::frontend::MessengerOverlayScreen*>(self)->Initialize(argument);
}

}  // namespace nfs::sweep18

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

void* NFS_THISCALL Construct_54b330(void* self, void* record) {
    return static_cast<EditGameDetails*>(self)->Initialize(record);
}

}  // namespace nfs::frontend

namespace nfs::sweep18 {
void NFS_THISCALL Apply_54b500(void* self) {
    static_cast<::nfs::frontend::EditGameDetails*>(self)->ApplySelectedMode();
}

}  // namespace nfs::sweep18

namespace nfs::sweep48 {
void* NFS_THISCALL Construct_54b5e0(void* self, void* argument) {
    return static_cast<::nfs::frontend::OnlineRaceMenu*>(self)->Initialize(argument);
}

}  // namespace nfs::sweep48

namespace nfs::sweep13 {void* GetSingleton_799f50();
}  // namespace nfs::sweep13




namespace nfs::frontend {
// 0054D1B0: thiscall, RET4, returns the complete screen.
void* NFS_THISCALL Construct_54d1b0(void* self, void* record) {
    return static_cast<MessengerRecipientScreen*>(self)->Initialize(record);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054ad10, nfs::sweep48::StepList_54ad10);
NFS_DIAGNOSTIC_CODE(0x0054ad10, nfs::sweep48::StepList_54ad10);
NFS_BIND_CODE(0x0054af60, nfs::frontend::Publish_54af60);
NFS_DIAGNOSTIC_CODE(0x0054af60, nfs::frontend::Publish_54af60);
NFS_BIND_CODE(0x0054af70, nfs::sweep18::Construct_54af70);
NFS_DIAGNOSTIC_CODE(0x0054af70, nfs::sweep18::Construct_54af70);
NFS_BIND_CODE(0x0054b330, nfs::frontend::Construct_54b330);
NFS_DIAGNOSTIC_CODE(0x0054b330, nfs::frontend::Construct_54b330);
NFS_BIND_CODE(0x0054b500, nfs::sweep18::Apply_54b500);
NFS_DIAGNOSTIC_CODE(0x0054b500, nfs::sweep18::Apply_54b500);
NFS_BIND_CODE(0x0054b5e0, nfs::sweep48::Construct_54b5e0);
NFS_DIAGNOSTIC_CODE(0x0054b5e0, nfs::sweep48::Construct_54b5e0);
NFS_BIND_CODE(0x0054d1b0, nfs::frontend::Construct_54d1b0);
NFS_DIAGNOSTIC_CODE(0x0054d1b0, nfs::frontend::Construct_54d1b0);
