#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/widgets/feobject.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/stats/race_countdown_notices.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void* NFS_THISCALL SlotAt8_78bbe0(void*);
void* NFS_THISCALL SlotAt1c_78bcc0(void*);
template<unsigned CircleKey, unsigned RowKey, auto Table>
void NFS_THISCALL RefreshPingCircles(void*, int);
}
namespace nfs::sweep07 {
template<unsigned KindHash>
void NFS_THISCALL RefreshTrackedEntry(void*, unsigned);
}
namespace nfs::stl { void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned); }
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::net {
void* NFS_THISCALL Entry_78c380(void*, int);
void* NFS_THISCALL TableWord_78c240(void*);
void* NFS_THISCALL LockedFind_790920(void*, unsigned);
unsigned NFS_THISCALL LockedWordAt_793850(void*, unsigned);
void* Refresh_83f560(void*);
}
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }

namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(address);
}
const void* Key(unsigned key) { return reinterpret_cast<const void*>(key); }
float Constant(unsigned address) { return *::nfs::OpaqueAt<const float>(address); }

// Borrowed prefix of the existing 0x44-byte room-row datum; no new ownership.
struct __attribute__((may_alias)) ReadyRecord {
    unsigned char unk_00[0x14];
    unsigned char enabled;
    unsigned char unk_15[0x14];
    unsigned char forcedReady;
};
static_assert(offsetof(ReadyRecord, enabled) == 0x14);
static_assert(offsetof(ReadyRecord, forcedReady) == 0x29);

constexpr unsigned kHidden = 0x00163c76;
constexpr unsigned kReady = 0xf4e45f25;
constexpr unsigned kWaiting = 0x039da474;
constexpr unsigned kInactive = 0x0016a259;
constexpr unsigned kActive = 0x001ca7c0;
constexpr unsigned kNotice = 0x07792134;
constexpr unsigned kReadySummary = 0x6a0831f6;
constexpr unsigned kMessageText = 0x2d6970c7;
enum class ReadyMessage : unsigned {
    WaitingForLocal = 0x1a9afbfe, MissingParticipants = 0x8c68dfb4,
    PopulationChanged = 0x5fd01268, SessionBusy = 0x06f816e4,
    PeerNotice = 0x148f8752, SessionNotice = 0x3cd25d49
};

void SelectIndicator(void* widget, unsigned key) {
    if (widget == nullptr) return;
    void* const entry = static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(Key(key));
    if (entry == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0;
}
// Call the existing row policies directly; their algorithms and bindings stay shared.
using SessionPing = int NFS_THISCALL(void*, unsigned);
void HidePing(void* screen, unsigned row) {
    RefreshPingCircles<0x0000ccfau, 0x0016a259u, NFS_COPY_LOCATION(data_008F32FC)>(
        screen, static_cast<int>(row));
}
void ClearTrackedName(void* screen, unsigned row) {
    ::nfs::sweep07::RefreshTrackedEntry<0x0016a259u>(screen, row);
}
}

void* OnlineGameRoomScreen::FindReadyIndicator(const char* name, unsigned key) {
    if (name == nullptr) return nullptr;
    // Native holds the wrapper before length, uses fresh global for active lookup,
    // and dereferences the held wrapper only after a failed active lookup.
    void* const heldWrapper = Global<void*>(NFS_AT_INT(publishedFrontendController));
    if (::nfs::TextLength(name) == 0) return nullptr;
    void* owner;
    if (Global<int>(NFS_AT_INT(bss_0091D218)) > 0) {
        owner = FEPackageManager::Current()->FindPackage(name);
    } else {
        auto* const activeEngine = static_cast<FEngine*>(At<void*>(
            Global<void*>(NFS_AT_INT(publishedFrontendController)), 0));
        owner = activeEngine->activePackages.FindByName(name);
        if (owner == nullptr) {
            owner = static_cast<FEngine*>(At<void*>(heldWrapper, 0))->FindIdlePackage(name);
        }
    }
    return owner != nullptr ? FindByMatcher(owner, Key(key)) : nullptr;
}

void OnlineGameRoomScreen::ClearReadyIndicator(unsigned widget, unsigned entry) {
    const char* const name = static_cast<volatile OnlineGameRoomScreen*>(this)->base.packageName;
    if (name == nullptr) return;
    void* const owner = LookupName(Global<void*>(NFS_AT_INT(publishedFrontendController)), name);
    SelectIndicator(owner != nullptr ? FindByMatcher(owner, Key(widget)) : nullptr, entry);
}

void OnlineGameRoomScreen::PublishReadyMessage(unsigned message) {
    ClearReadyIndicator(kNotice, kActive);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(
        static_cast<volatile OnlineGameRoomScreen*>(this)->base.packageName), kMessageText, message);
}

void OnlineGameRoomScreen::RefreshReadyState() {
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    void* const sessions = ::nfs::sweep13::GetSingleton_79bac0();
    void* const localSession = SlotAt8_78bbe0(::nfs::net::RosterOwnerPrefix::Instance());
    void* const roomSession = SlotAt1c_78bcc0(sessions);
    const unsigned initialCount = fields->rows.displayRowCount;
    fields->hasForcedReady = 0;
    if (initialCount != 0) {
        unsigned index = 0;
        do {
            void* link = ::nfs::stl::RingNodeAt_45d380(&rows.rows, index);
            if (link != nullptr) link = static_cast<unsigned char*>(link) - 4;
            auto* const record = static_cast<volatile ReadyRecord*>(rows.DatumForRow(link));
            const char* const name = fields->base.packageName;
            const unsigned next = index + 1u;
            const unsigned hash = ::nfs::str::HashFormatted(
                reinterpret_cast<const char*>(NFS_AT_INT(gameRoomReadyFormat)), next);
            void* const widget = FindReadyIndicator(name, hash);
            if (record == nullptr || record->enabled == 0) {
                SelectIndicator(widget, kHidden);
            } else if (record->forcedReady == 0 &&
                       (index == 0 || ::nfs::net::LockedWordAt_793850(sessions, index) == 3)) {
                void* const peer = ::nfs::net::LockedFind_790920(sessions, index);
                const bool ready = localSession == nullptr && peer != nullptr && At<int>(peer, 0x18) > 0;
                SelectIndicator(widget, ready ? kReady : kWaiting);
            } else {
                SelectIndicator(widget, kReady);
                fields->hasForcedReady = 1;
            }
            index = next;
        } while (index < fields->rows.displayRowCount);
    }
    ClearReadyIndicator(kReadySummary, fields->hasForcedReady != 0 ? kActive : kInactive);
    // SUB wraps in 32 bits before signed FILD; no intermediate F32 publication.
    const unsigned now = Global<unsigned>(NFS_AT_INT(publishedWallClockTicks));
    const unsigned difference = static_cast<unsigned>(fields->statusDeadline) - now;
    const long double elapsed = static_cast<long double>(__builtin_bit_cast(int, difference)) *
        Constant(NFS_AT_INT(sharedQuarterMillisecond));
    if (elapsed > Constant(NFS_AT_INT(sharedFloatZero))) return;
    ClearReadyIndicator(kNotice, kInactive);
    RefreshReadyMessage(localSession, roomSession);
}

void OnlineGameRoomScreen::RefreshReadyMessage(void* localSession, void* roomSession) {
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    if (roomSession != nullptr) {
        if (localSession == nullptr && fields->unk_11a5 == 0) {
            PublishReadyMessage(static_cast<unsigned>(ReadyMessage::WaitingForLocal)); return;
        }
        const int allowed = At<unsigned char>(Global<void*>(NFS_AT_INT(bss_0091CF90)), 0x138);
        if (allowed > At<int>(roomSession, 0x24)) {
            PublishReadyMessage(static_cast<unsigned>(ReadyMessage::MissingParticipants)); return;
        }
        const unsigned count = ::nfs::net::ReportingRuntime::PeerCount(
            ::nfs::net::ReportingRuntime::Global()) + 1u;
        if (count != At<unsigned>(roomSession, 0x24)) {
            PublishReadyMessage(static_cast<unsigned>(ReadyMessage::PopulationChanged)); return;
        }
    }
    const int stage = Global<int>(NFS_AT_INT(data_008F32BC));
    if (stage >= 0 && stage <= 5) {
        PublishReadyMessage(static_cast<unsigned>(ReadyMessage::SessionBusy)); return;
    }
    volatile auto& notices = ::nfs::net::PendingRaceCountdownNotices();
    if (notices.hurryDown != 0) {
        PublishReadyMessage(static_cast<unsigned>(ReadyMessage::PeerNotice));
        notices.hurryDown = 0;
    } else if (notices.hurryUp != 0) {
        PublishReadyMessage(static_cast<unsigned>(ReadyMessage::SessionNotice));
        notices.hurryUp = 0;
    } else return;
    const long double next =
        ((static_cast<long double>(Global<int>(NFS_AT_INT(publishedWallClockTicks))) *
            Constant(NFS_AT_INT(sharedQuarterMillisecond)) + Constant(NFS_AT_INT(rdata_0089A490))) *
            Constant(NFS_AT_INT(sharedFloat4000))) + Constant(NFS_AT_INT(sharedGeneralHalf));
    fields->statusDeadline = ::nfs::math::IntegerConversion::ToInt32(next);
}

void OnlineGameRoomScreen::ClearPingRow(unsigned row) {
    HidePing(this, row);
    ClearTrackedName(this, row);
}
void OnlineGameRoomScreen::ShowNamedPingRow(unsigned row) {
    HidePing(this, row);
    ::nfs::sweep07::RefreshTrackedEntry<0x001ca7c0u>(this, row);
}
void OnlineGameRoomScreen::ShowMeasuredPingRow(void* sessions, unsigned index, unsigned row) {
    ClearTrackedName(this, row);
    const int ping = ::nfs::CodeAt<SessionPing>(0x007938a0)(sessions, index);
    if (ping < 0) RefreshPingCircles<0x5e40072fu, 0x001ca7c0u, NFS_COPY_LOCATION(data_008F32FC)>(
        this, static_cast<int>(row));
    else if (ping <= 0x32) RefreshPingCircles<0xe8ee5b38u, 0x0016a259u, NFS_COPY_LOCATION(data_008F32FC)>(
        this, static_cast<int>(row));
    else if (ping <= 0x96) ShowModeratePing(this, row);
    else ShowPoorPing(this, row);
}

void OnlineGameRoomScreen::RefreshPingRows() {
    void* const sessions = ::nfs::sweep13::GetSingleton_79bac0();
    void* const core = ::nfs::net::ReportingRuntime::Global();
    int latency = -1;
    if (At<void*>(Global<void*>(NFS_AT_INT(bss_0091CF90)), 0x13c) == nullptr) latency = 0;
    else if (::nfs::net::TableWord_78c240(core) != nullptr &&
             ::nfs::net::Entry_78c380(core, 0) != nullptr &&
             At<int>(::nfs::net::Entry_78c380(core, 0), 0x88) == 3) {
        void* const player = ::nfs::net::Entry_78c380(core, 0);
        void* const status = ::nfs::net::Refresh_83f560(At<void*>(player, 0x9c));
        latency = At<int>(status, 0xc);
    }
    ::nfs::net::PersonaRecordCache::PublishLatencyLocked(latency);
    if (SlotAt1c_78bcc0(sessions) == nullptr || At<int>(SlotAt1c_78bcc0(sessions), 0) <= 0) {
        HidePing(this, 1); return;
    }
    const int count = At<int>(SlotAt1c_78bcc0(sessions), 0x24);
    int index = 0;
    for (; index < count; ++index) {
        const unsigned row = static_cast<unsigned>(index) + 1u;
        const unsigned state = ::nfs::net::LockedWordAt_793850(sessions, static_cast<unsigned>(index));
        void* const record = ::nfs::net::LockedFind_790920(sessions, static_cast<unsigned>(index));
        if (record == nullptr || (state == 0 && index != 0)) ClearPingRow(row);
        else if (state == 0 || state == 3) ShowMeasuredPingRow(sessions, static_cast<unsigned>(index), row);
        else ShowNamedPingRow(row);
    }
    for (unsigned row = static_cast<unsigned>(index) + 1u; row <= 4u; ++row) ClearPingRow(row);
    HidePing(this, 1);
}
} // namespace nfs::frontend
