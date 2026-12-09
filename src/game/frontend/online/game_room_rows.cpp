#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL SelectInEveryChild_586760(void* self, const void* key);
void NFS_THISCALL Select_5929d0(void* self, void* slot);
void NFS_THISCALL Unmark_5a5790(void* self, void* datum);
void* NFS_THISCALL Counterpart_592410(void* self, const void* key);
void* NFS_THISCALL PushEntry_5868e0(void* self, void* node);
void* NFS_THISCALL SlotAt1c_78bcc0(void* self);
void* NFS_THISCALL SlotAt8_78bbe0(void* self);
}
namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}
namespace nfs::str {
int Compare(const char* left, const char* right);
int FormatIgnoringSize(char* destination, int , const char* format, ...);
}
namespace nfs::sweep08 {
int NFS_THISCALL FindIndexOf_586cf0(void* self, void* target);
}
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}
namespace nfs::sweep22 {
void NFS_THISCALL DropRing_586d40(void* self);
void NFS_THISCALL Relayout_5926b0(void* self, unsigned char full);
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

using DropRingFn = void NFS_THISCALL(void* self);


using NameRowFn = void NFS_THISCALL(void* self, const char* name, int flag);

using FormatFn = int(char* destination, int size, const char* format, ...);

using PushEntryFn = void* NFS_THISCALL(void* self, void* node);
using AdoptFn = void NFS_THISCALL(void* self, void* node);

using HashFormattedFn = unsigned(const char* format, ...);

using FindEntryFn = void* NFS_THISCALL(void* self, const void* key);
using MakeCurrentFn = void NFS_THISCALL(void* self, void* entry, char force);

using LayoutFn = void NFS_THISCALL(void* self, unsigned char full);

using SelectFn = void NFS_THISCALL(void* self, const void* key);


using SingletonFn = void*();

using SlotOfFn = void* NFS_THISCALL(void* self);

using FindIndexFn = int NFS_THISCALL(void* self, void* target);



using CounterpartFn = void* NFS_THISCALL(void* self, const void* node);

using RingNodeAtFn = void* NFS_THISCALL(void* head, unsigned count);

using MakeNodeCurrentFn = void NFS_THISCALL(void* self, void* node);

using CompareFn = int(const char* left, const char* right);

using PublishFn = int(const char* screen, unsigned widget, unsigned value);

const char* const kStatusFormat = reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089DD60));
const char* const kReadyFormat = reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089DD6C));
const char* const kHighlightFormat = reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089DD50));
const char* const kRowTextFormat = reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089C858, 0x78));
const char* const kEmpty = reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel));

inline __attribute__((always_inline)) void MakeRow(void* list) {
    void* row = ::nfs::memory::runtime::Allocate(0x44u);
    if (row != nullptr) {
        void* const head = static_cast<unsigned char*>(row) + 0xc;
        At<void*>(head, 0x0) = head;
        At<void*>(head, 0x4) = head;
        At<unsigned char>(row, 0x14) = 1u;
        ::nfs::StoreWord(row, 0x00, NFS_AT(rdata_0089DD1C, 0x10));
        At<unsigned>(row, 0x18) = 0u;
        At<unsigned>(row, 0x1c) = 0u;
        At<unsigned>(row, 0x20) = 0u;
        At<unsigned>(row, 0x24) = 0u;
        At<unsigned char>(row, 0x28) = 0u;
        At<unsigned char>(row, 0x29) = 0u;
        At<int>(row, 0x3c) = -1;
        At<unsigned char>(row, 0x40) = 0u;
        At<unsigned char>(row, 0x2a) = 0u;
    }

    ::nfs::CodeAt<NameRowFn>(0x0051dcf0u)(row, kEmpty, 0);
    ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(static_cast<char*>(row) + 0x2a, 0x10,
                                         kRowTextFormat);

    ::nfs::Named<PushEntryFn>(&::nfs::frontend::PushEntry_5868e0)(list, row);
    ::nfs::Named<AdoptFn>(&::nfs::frontend::Unmark_5a5790)(list, row);
}

inline __attribute__((always_inline)) void ClearKeyedEntry(void* self,
                                                           const char* format,
                                                           int number,
                                                           unsigned entry_key) {
    const char* const screen = At<const char*>(self, 0x10);
    const unsigned key =
        ::nfs::CodeAt<HashFormattedFn>(0x00573140u)(format, number);
    if (screen == nullptr) {
        return;
    }
    void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
    if (owner == nullptr) {
        return;
    }
    void* const widget = static_cast<FEPackage*>(owner)->FindObjectByHash(key);
    if (widget == nullptr) {
        return;
    }
    void* const entry = static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(entry_key));
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0u;
}

inline __attribute__((always_inline)) void* BackFour(void* pointer) {
    if (pointer == nullptr) {
        return nullptr;
    }
    return ::nfs::Opaque(static_cast<unsigned char*>(pointer) - 4);
}

}

void OnlineGameRoomScreen::RebuildStatusRows() {
    void* const self = this;

    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    void* const list = static_cast<unsigned char*>(self) + 0x30;
    ::nfs::Named<DropRingFn>(&::nfs::sweep22::DropRing_586d40)(list);

    int index = 0;
    while (index < static_cast<int>(NFS_OBJ(lobbySharedLimits, .playerLimitAndPlatformId)) + 1) {
        MakeRow(list);
        ClearKeyedEntry(self, kStatusFormat, index + 1, 0x0016a259u);
        ++index;
    }

    ::nfs::CodeAt<LayoutFn>(0x0059b710u)(list, 1u);
    void* const held = At<void*>(list, 0x2c);
    if (held != nullptr) {
        ::nfs::Named<SelectFn>(&::nfs::frontend::SelectInEveryChild_586760)(
            held, reinterpret_cast<const void*>(0x249db7b7u));
    }
    ::nfs::Named<LayoutFn>(&::nfs::sweep22::Relayout_5926b0)(list, 1u);

    if (fields->childScreenOpen == 0u) {
        static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->UpdateSelectionLabel();
    }

}

void OnlineGameRoomScreen::RebuildReadyRows() {
    void* const self = this;

    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    void* const list = static_cast<unsigned char*>(self) + 0x30;

    void* const roster = ::nfs::Named<SlotOfFn>(&::nfs::frontend::SlotAt1c_78bcc0)(
        ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)());

    (void)::nfs::Named<SlotOfFn>(&::nfs::frontend::SlotAt8_78bbe0)(
        ::nfs::net::RosterOwnerPrefix::Instance());

    const int place =
        ::nfs::Named<FindIndexFn>(&::nfs::sweep08::FindIndexOf_586cf0)(list, fields->rows.selectedRow);

    void* const record = static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum;
    void* const holder =
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;
    const unsigned shared_name_hash = ::nfs::CodeAt<HashFormattedFn>(0x00573140u)(
        ::nfs::frontend::SelectedIdentityStorage(holder));

    unsigned own_name_hash = 0u;
    void* by_own_name = nullptr;
    void* by_shared_name = nullptr;

    if (roster == nullptr) {
        RebuildStatusRows();
        return;
    }
    if (At<unsigned char>(::nfs::net::LobbyCore::Global(), 0x71) ==
        1u) {
        RebuildStatusRows();
        return;
    }

    if (fields->rows.selectedRow != static_cast<volatile OnlineGameRoomScreen*>(self)->rememberedSelection && record != nullptr) {
        own_name_hash = ::nfs::CodeAt<HashFormattedFn>(0x00573140u)(
            static_cast<const char*>(record) + 0x2a);
    }

    ::nfs::Named<DropRingFn>(&::nfs::sweep22::DropRing_586d40)(list);
    static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->RebuildMemberRows();

    for (int ready = At<int>(roster, 0x24); ready < At<int>(roster, 0x20);
         ++ready) {
        OnlineGameRoomScreen::AppendReadyRow(this, ready);
    }

    int index = At<int>(roster, 0x20);
    while (index < static_cast<int>(NFS_OBJ(lobbySharedLimits, .playerLimitAndPlatformId))) {
        MakeRow(list);
        ClearKeyedEntry(self, kReadyFormat, index + 1, 0x0016a259u);
        ClearKeyedEntry(self, kStatusFormat, index + 1, 0x0016a259u);
        ClearKeyedEntry(self, kHighlightFormat, index + 1, 0x7ab5521au);
        ++index;
    }

    void* node = BackFour(fields->rows.rows.next);
    for (unsigned turn = 1u; turn < fields->rows.displayRowCount; ++turn) {
        node = BackFour(At<void*>(node, 0x4));

        const char* const text =
            static_cast<const char*>(
                ::nfs::Named<CounterpartFn>(&::nfs::frontend::Counterpart_592410)(list, node)) +
            0x2a;
        const unsigned hash = ::nfs::CodeAt<HashFormattedFn>(0x00573140u)(text);

        if (own_name_hash != 0u && own_name_hash == hash &&
            ::nfs::Named<CompareFn>(&::nfs::str::Compare)(text, kEmpty) != 0) {
            by_own_name = node;
        }
        if (shared_name_hash == hash) {
            by_shared_name = node;
        }
    }

    ::nfs::CodeAt<LayoutFn>(0x0059b710u)(list, 1u);

    void* current = nullptr;
    if (fields->selectedOwnName == 0u && by_shared_name != nullptr) {
        fields->selectedOwnName = 1u;
        current = by_shared_name;
    } else {
        current = by_own_name;
        if (current == nullptr) {
            unsigned count = static_cast<unsigned>(place);
            if (count != 0u) {
                --count;
            }
            current = BackFour(::nfs::Named<RingNodeAtFn>(&::nfs::stl::RingNodeAt_45d380)(
                static_cast<unsigned char*>(self) + 0x38, count));
        }
    }
    ::nfs::Named<MakeNodeCurrentFn>(&::nfs::frontend::Select_5929d0)(list, current);

    NFS_OBJ(bss_0091CA80) = static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum;

    void* const held = At<void*>(list, 0x2c);
    if (held != nullptr) {
        ::nfs::Named<SelectFn>(&::nfs::frontend::SelectInEveryChild_586760)(
            held, reinterpret_cast<const void*>(0x249db7b7u));
    }
    ::nfs::Named<LayoutFn>(&::nfs::sweep22::Relayout_5926b0)(list, 1u);

    void* const chosen = static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum;
    if (chosen != nullptr &&
        ::nfs::Named<CompareFn>(&::nfs::str::Compare)(
            static_cast<const char*>(chosen) + 0x2a,
            ::nfs::frontend::SelectedIdentityStorage(holder)) == 0) {
        ::nfs::CodeAt<PublishFn>(0x00525220u)(static_cast<volatile OnlineGameRoomScreen*>(self)->base.packageName,
                                                  0x478f18d7u, 0x36282214u);
    } else {
        ::nfs::CodeAt<PublishFn>(0x00525220u)(static_cast<volatile OnlineGameRoomScreen*>(self)->base.packageName,
                                                  0x478f18d7u, 0x552094e0u);
    }

}

}
