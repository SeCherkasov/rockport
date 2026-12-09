#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/legacy/richpresence.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/sessions/sessionrecords.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/game_room_screen.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {int ParseInt(const char* text, int fallback);
}

namespace nfs::net {
}

namespace nfs::frontend {
void* NFS_THISCALL SlotAt8_78bbe0(void* self);
void* NFS_THISCALL SlotAt1c_78bcc0(void* self);
}

namespace nfs::net {
void* OnceObject_793910();
}


namespace nfs::sweep13 {void* GetSingleton_79bac0();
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

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}

void OnlineGameRoomScreen::PublishSettings() {
    void* const self = this;

    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    using SetRecordFn = void NFS_THISCALL(void* self, const void* record);
    using SetTextFn = void NFS_THISCALL(void* self, const void* text);

    if (fields->settingsDirty == 0) {
        return;
    }
    fields->settingsDirty = 0;

    void* slot = ::nfs::frontend::SlotAt1c_78bcc0(
        ::nfs::sweep13::GetSingleton_79bac0());
    if (slot == nullptr) {
        return;
    }

    const void* const record = Bytes(slot, 0x28);
    ::nfs::CodeAt<SetRecordFn>(0x00791540u)(::nfs::net::OnceObject_793910(), record);

    const char* field = ::nfs::net::ParameterLookup::Find(
        reinterpret_cast<const char*>(Bytes(slot, 0x90)),
        reinterpret_cast<const char*>(NFS_AT(onlineEventKey)));
    const int parsed = ::nfs::str::ParseInt(field, 0);
    static_cast<net::RichPresence*>(net::OnceObject_793910())->SetEventHash(
        static_cast<unsigned>(parsed));

    const unsigned privacy = At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x144);
    static_cast<net::RichPresence*>(net::OnceObject_793910())->SetPrivacy(privacy);

    const void* const description = Bytes(NFS_OBJ(bss_0091CF90, .field_00), 0x145);
    ::nfs::CodeAt<SetTextFn>(0x00791640u)(::nfs::net::OnceObject_793910(), description);

    const unsigned sessionFlag = At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x173);
    static_cast<net::RichPresence*>(net::OnceObject_793910())->SetSessionFlag(sessionFlag);

    RebuildReadyRows();

    if (::nfs::frontend::SlotAt8_78bbe0(
            ::nfs::net::RosterOwnerPrefix::Instance()) != nullptr) {
        OnlineGameRoomScreen::PublishRaceDetails(static_cast<OnlineGameRoomScreen*>(self));
    }

}

}
