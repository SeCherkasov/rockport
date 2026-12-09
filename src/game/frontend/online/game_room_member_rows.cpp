#include "game/frontend/packages/fepackage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/frontend/online/game_room_members_detail.h"
#include "game/frontend/widgets/feobject.h"
#include "core/fill.h"
namespace nfs::frontend {
void* NFS_THISCALL SlotAt1c_78bcc0(void*);
void* NFS_THISCALL SlotAt8_78bbe0(void*);
void* SingletonAt9b4c08();
void* NFS_THISCALL PushEntry_5868e0(void*, void*);
void NFS_THISCALL MarkPeer_592710(void*, void*);
void* NFS_THISCALL LookupName(void*, const char*);
}
namespace nfs::str { int Compare(const char*, const char*); char* Copy(char*, const char*); unsigned HashFormatted(const char*, ...); }
namespace nfs::sweep13 { void* GetSingleton_79bac0(); void* GetSingleton_796d30(); }
namespace nfs::net { void* NFS_THISCALL LockedFind_790920(void*, unsigned); }
namespace nfs::frontend {
namespace {
using namespace game_room_members;
using ForcedReadyFn = unsigned char NFS_THISCALL(void*, int);
using NameRowFn = void NFS_THISCALL(void*, void*, int);
using CopyBoundedFn = int(void*, int, const char*);
using SessionFn = void* NFS_THISCALL(void*, int);
using HasChannelFn = int NFS_THISCALL(void*, void*);
using ReadPairFn = bool NFS_THISCALL(void*, const char*, void*, void*);
using ReadValueFn = bool NFS_THISCALL(void*, const char*, void*, void*);
using ReadWordFn = bool NFS_THISCALL(void*, const char*, void*);

void PublishMemberName(const char* text, void* heldSettings) {
    // The native 64-byte send writes only the first 32 bytes of its workspace.
    // The remaining bytes have no established initialized-value contract.
    unsigned char packet[64];
    ZeroWordsBlock(packet, 8);
    const char* const current = ::nfs::frontend::SelectedIdentityStorage(Field(heldSettings, 0x134));
    if (str::Compare(text, current) != 0) {
        str::Copy(reinterpret_cast<char*>(packet), text);
        void* const network = SingletonAt9b4c08();
        net::RequestCompletionSession::SendPayloadRequest(
            static_cast<net::RequestCompletionSession*>(At<void*>(network, 0xf8)),
            packet, reinterpret_cast<void*>(sizeof(packet)));
    }
}

void LoadPeerData(OnlineGameRoomScreen* screen, MemberRow* row, void* list, void* roster, const char* text) {
    unsigned reach = 0;
    void* const connection = sweep13::GetSingleton_796d30();
    void* const session = CodeAt<SessionFn>(0x0078bda0u)(list, 0);
    bool complete = false;
    if (CodeAt<HasChannelFn>(0x007995d0u)(connection, Field(roster, 0x10)) != 0 &&
        CodeAt<ReadPairFn>(0x007996b0u)(connection, text, &row->firstPeerValue, &row->secondPeerValue) &&
        CodeAt<ReadValueFn>(0x00799820u)(connection, text, &row->latency, session) &&
        CodeAt<ReadWordFn>(0x00799a30u)(connection, text, &reach)) {
        static_cast<volatile MemberRow*>(row)->peerDataReady = 1;
        complete = true;
    }
    if (!complete) {
        net::PersonaRecordCache::FindOrRequest(
            static_cast<net::PersonaRecordCache::Storage*>(connection), text,
            CodeAddress<void*>(0x005135d0u), screen);
    }
    // The subsequent native reach-table scan has no store, call, or live result.
}

void ActivateMemberWidget(const char* heldPackage, unsigned key) {
    if (heldPackage == nullptr) return;
    void* const owner = LookupName(MessageHub(), heldPackage);
    if (owner == nullptr) return;
    auto* const widget = static_cast<FEPackage*>(owner)->FindObjectByHash(key);
    if (widget == nullptr) return;
    void* const script = widget->FindScript(reinterpret_cast<const void*>(0x1ca7c0u));
    if (script != nullptr) {
        widget->MakeScriptCurrent(script, 0);
        At<void*>(script, 0x10) = nullptr;
    }
}
} // namespace

void OnlineGameRoomScreen::RebuildMemberRows() {
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    void* const sessions = sweep13::GetSingleton_79bac0();
    void* const roster = SlotAt1c_78bcc0(sessions);
    void* const gate = SlotAt8_78bbe0(::nfs::net::RosterOwnerPrefix::Instance());
    const int initialCount = At<int>(roster, 0x24);
    void* node = fields->rows.selectedRow;
    if (initialCount <= 0) return;
    int index = 0;
    do {
        void* const next = At<void*>(node, 4);
        node = next != nullptr ? static_cast<unsigned char*>(next) - 4 : nullptr;
        void* const item = net::LockedFind_790920(sessions, static_cast<unsigned>(index));
        if (item == nullptr) {
            OnlineGameRoomScreen::AppendReadyRow(this, index);
            ++index;
            continue;
        }
        MemberRow* const row = CreateMemberRow();
        const char* const text = static_cast<const char*>(item) + 4;
        if (gate != nullptr) {
            void* const state = Settings();
            if ((At<unsigned>(state, 0x12c) & 0x40u) == 0) PublishMemberName(text, state);
        }
        static_cast<volatile MemberRow*>(row)->forcedReady = CodeAt<ForcedReadyFn>(0x007937e0u)(sessions, index);
        CodeAt<NameRowFn>(0x0051dcf0u)(row, const_cast<char*>(text), 0);
        CodeAt<CopyBoundedFn>(0x00515e20u)(row->name, 16, text);
        LoadPeerData(this, row, sessions, roster, text);
        PushEntry_5868e0(&rows, row);
        MarkPeer_592710(&rows, row);
        // 5381AF holds the package before the formatter call at 5381B9.
        const char* const package = fields->base.packageName;
        const unsigned key = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089DD40)), index + 1);
        ActivateMemberWidget(package, key);
        ++index;
    } while (index < At<int>(roster, 0x24));
}
} // namespace nfs::frontend
