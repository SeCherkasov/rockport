#include "core/hook.h"
#include "game/frontend/settings/player_settings_row.h"

#include "core/original.h"
#include "game/attrib/vehicle/camera_mode_availability.h"
#include "game/frontend/settings/option_records.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

int SelectSettingsPlayer(int player) {
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA24)) =
        static_cast<unsigned>(player);
    return player;
}

unsigned Identity_56ebc0(unsigned value);
void* AcquireSharedRecord_634370();

namespace {
constexpr unsigned kDecrease = 0x9120409eu;
constexpr unsigned kIncrease = 0xb5971bf1u;
constexpr unsigned kDirtyText = 0x00400000u;

struct __attribute__((may_alias)) SettingsOwner {
    unsigned char unk_00[0x10];
    unsigned char* storedOptions;
};
struct __attribute__((may_alias)) RowLabel {
    unsigned table;
    unsigned char unk_04[0x18];
    unsigned flags;
    unsigned char unk_20[0x40];
    unsigned hash;
};
static_assert(offsetof(RowLabel, flags) == 0x1c);
static_assert(offsetof(RowLabel, hash) == 0x60);

using KeyCallback = void NFS_THISCALL(void*, unsigned);
using DrawCallback = unsigned NFS_THISCALL(void*);
struct __attribute__((may_alias)) RowCallbacks {
    void* unk_00[3];
    DrawCallback* draw;
    void* unk_10[10];
    KeyCallback* accept;
};
static_assert(offsetof(RowCallbacks, accept) == 0x38);

volatile PlayerSettings* CurrentPlayer() {
    // Native reads the selected index before the owner and its +0x10 record.
    const unsigned player =
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA24));
    auto* const owner =
        *reinterpret_cast<SettingsOwner* volatile*>(NFS_AT(bss_0091CF90));
    unsigned char* const records =
        static_cast<volatile SettingsOwner*>(owner)->storedOptions;
    // Preserve the native wrapped 32-bit address calculation without adding
    // a player-index bounds policy.
    const unsigned address = reinterpret_cast<unsigned>(records) +
                             0x80u + player * 0x14u;
    return reinterpret_cast<volatile PlayerSettings*>(address);
}

volatile unsigned char& PlayerFlag(volatile PlayerSettings* player,
                                   PlayerOptionFlag field) {
    if (field == PlayerOptionFlag::Field87) {
        return player->controllerVariant;
    }
    return player->unk_00[static_cast<unsigned>(field)];
}

bool IsStepKey(unsigned key) {
    return key == kDecrease || key == kIncrease;
}

void FlipPair(volatile unsigned char& field) {
    unsigned value = field;
    if (value == 0u) {
        value = 1u;
    } else if (value == 1u) {
        value = 0u;
    }
    // The original also writes unchanged values outside the pair.
    field = static_cast<unsigned char>(value);
}

unsigned PublishLabel(volatile RowLabel* label, unsigned name,
                      unsigned nullReply) {
    if (label == nullptr) {
        return nullReply;
    }
    label->flags = label->flags | kDirtyText;
    label->hash = name;
    void* const listener =
        *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091DD08));
    if (listener != nullptr) {
        using Notify = void NFS_THISCALL(void*, volatile RowLabel*);
        auto* const table = *reinterpret_cast<Notify***>(listener);
        table[0](listener, label);
    }
    const unsigned flags = (label->flags & ~2u) | kDirtyText;
    label->flags = flags;
    return flags;
}

volatile PlayerSettings* PlayerAtRecords(unsigned char* records, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(records) +
                             0x80u + index * 0x14u;
    return reinterpret_cast<volatile PlayerSettings*>(address);
}

SettingsOwner* FreshSettingsOwner() {
    return *reinterpret_cast<SettingsOwner* volatile*>(NFS_AT(bss_0091CF90));
}

unsigned FreshPlayerIndex() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA24));
}

volatile PlayerSettings* PlayerAtIndex(unsigned index) {
    auto* const owner = FreshSettingsOwner();
    unsigned char* const records =
        static_cast<volatile SettingsOwner*>(owner)->storedOptions;
    return PlayerAtRecords(records, index);
}

using ActivateDevice = void NFS_THISCALL(void*);
struct __attribute__((may_alias)) InputDeviceCallbacks {
    void* unk_00[6];
    ActivateDevice* activate;
};
static_assert(offsetof(InputDeviceCallbacks, activate) == 0x18);
}  // namespace

void PlayerSettingsRow::InitializeChoice(unsigned table) {
    row.Initialize(1u);
    static_cast<volatile PlayerSettingsRow*>(this)->row.table = table;
}

unsigned PlayerSettingsRow::AcceptAndRedraw(unsigned key) {
    auto* const heldTable = reinterpret_cast<volatile RowCallbacks*>(
        static_cast<volatile PlayerSettingsRow*>(this)->row.table);
    static_cast<volatile PlayerSettingsRow*>(this)->row.accepted = 1u;
    heldTable->accept(this, key);
    auto* const freshTable = reinterpret_cast<volatile RowCallbacks*>(
        static_cast<volatile PlayerSettingsRow*>(this)->row.table);
    return freshTable->draw(this);
}

unsigned PlayerSettingsRow::ToggleFlag(PlayerOptionFlag field, unsigned key) {
    if (IsStepKey(key)) {
        volatile unsigned char& flag = PlayerFlag(CurrentPlayer(), field);
        flag = flag == 0u ? 1u : 0u;
    }
    return AcceptAndRedraw(key);
}

unsigned PlayerSettingsRow::StepTransmission(unsigned key) {
    if (IsStepKey(key)) {
        FlipPair(CurrentPlayer()->unk_11);
    }
    return AcceptAndRedraw(key);
}

unsigned PlayerSettingsRow::StepPair(unsigned key) {
    if (IsStepKey(key)) {
        FlipPair(CurrentPlayer()->unk_12);
    }
    return AcceptAndRedraw(key);
}

unsigned PlayerSettingsRow::ToggleMask(unsigned key) {
    if (IsStepKey(key)) {
        volatile unsigned char& mask = CurrentPlayer()->unk_10;
        mask = mask != 0u ? 0u : 4u;
    }
    return AcceptAndRedraw(key);
}

void PlayerSettingsRow::PublishTitle(unsigned name) {
    auto* const label = static_cast<volatile RowLabel*>(
        static_cast<volatile PlayerSettingsRow*>(this)->row.primaryElement);
    PublishLabel(label, name, 0u);
}

unsigned PlayerSettingsRow::PublishValue(unsigned name, unsigned nullReply) {
    auto* const label = static_cast<volatile RowLabel*>(
        static_cast<volatile PlayerSettingsRow*>(this)->row.secondaryElement);
    return PublishLabel(label, name, nullReply);
}

unsigned PlayerSettingsRow::DrawTransmission() {
    PublishTitle(0xd31407e7u);
    const unsigned value = CurrentPlayer()->unk_11;
    const unsigned name = value == 0u ? 0x8cd532a0u
                                    : value == 1u ? 0x317d3005u : 0u;
    // Native SUB/DEC leaves this word in EAX on the null-label arm.
    return PublishValue(name, value == 0u ? 0u : value - 1u);
}

unsigned PlayerSettingsRow::DrawPair() {
    PublishTitle(0xdf06ed22u);
    const unsigned value = CurrentPlayer()->unk_12;
    const unsigned name = value == 0u ? 0x417b2604u
                                    : value == 1u ? 0x70dfe5c2u : 0u;
    return PublishValue(name, value == 0u ? 0u : value - 1u);
}

unsigned PlayerSettingsRow::DrawDrivingCamera() {
    static constexpr unsigned kNames[] = {
        0xc3e9ae58u, 0x414f19d7u, 0x5ae3441fu, 0x1ea4cec2u, 0x916039b4u
    };
    PublishTitle(0xf6ccdc5fu);
    const unsigned camera = CurrentPlayer()->unk_0c;
    const unsigned name = camera < 5u ? kNames[camera] : 0u;
    return PublishValue(name, name);
}

unsigned PlayerSettingsRow::DrawMask() {
    static constexpr unsigned kNames[] = {
        0x417b2604u, 0xc44d3943u, 0x17fafc32u, 0x1ea459f8u, 0x70dfe5c2u
    };
    PublishTitle(0x084bc378u);
    const unsigned mask = CurrentPlayer()->unk_10;
    const unsigned name = mask < 5u ? kNames[mask] : 0u;
    return PublishValue(name, name);
}

unsigned PlayerSettingsRow::ToggleDeviceFlag(unsigned key) {
    if (IsStepKey(key)) {
        // This action reads the owner and record before the selected index.
        auto* const owner = FreshSettingsOwner();
        unsigned char* const records =
            static_cast<volatile SettingsOwner*>(owner)->storedOptions;
        const unsigned index = FreshPlayerIndex();
        volatile unsigned char& flag =
            PlayerFlag(PlayerAtRecords(records, index), PlayerOptionFlag::Field84);
        flag = flag == 0u ? 1u : 0u;

        const unsigned freshIndex = FreshPlayerIndex();
        auto* const freshOwner = FreshSettingsOwner();
        unsigned char* const freshRecords =
            static_cast<volatile SettingsOwner*>(freshOwner)->storedOptions;
        if (PlayerFlag(PlayerAtRecords(freshRecords, freshIndex),
                       PlayerOptionFlag::Field84) != 0u) {
            // The port bytes begin at +0x0c; preserve native unchecked,
            // wrapped indexing and hold the signed byte across acquisition.
            const unsigned portAddress = reinterpret_cast<unsigned>(freshOwner) +
                                         0x0cu + freshIndex;
            const int port = *reinterpret_cast<volatile signed char*>(portAddress);
            void* const module = AcquireSharedRecord_634370();
            const unsigned deviceAddress = reinterpret_cast<unsigned>(module) +
                                           8u + static_cast<unsigned>(port) * 4u;
            void* const device = *reinterpret_cast<void* volatile*>(deviceAddress);
            if (device != nullptr) {
                auto* const table = *reinterpret_cast<InputDeviceCallbacks* volatile*>(device);
                table->activate(device);
            }
        }
    }
    return AcceptAndRedraw(key);
}

unsigned PlayerSettingsRow::StepDrivingCamera(const volatile unsigned& incomingKey) {
    unsigned index = FreshPlayerIndex();
    auto* const owner = FreshSettingsOwner();
    unsigned char* const records =
        static_cast<volatile SettingsOwner*>(owner)->storedOptions;
    const unsigned key = incomingKey;
    unsigned camera = PlayerAtRecords(records, index)->unk_0c;
    if (key == kDecrease) {
        do {
            --camera;
            if (static_cast<int>(camera) < 0) {
                camera = 6u;
            }
        } while (attrib::CameraModeAvailability::IsAllowed(
                     Identity_56ebc0(camera)) == 0u);
        index = FreshPlayerIndex();
    } else if (key == kIncrease) {
        do {
            ++camera;
            if (static_cast<int>(camera) > 6) {
                camera = 0u;
            }
        } while (attrib::CameraModeAvailability::IsAllowed(
                     Identity_56ebc0(camera)) == 0u);
        index = FreshPlayerIndex();
    }
    // Unknown messages still store the held value to the freshly read owner,
    // but retain the original index. Known messages refresh the index as well.
    PlayerAtIndex(index)->unk_0c = camera;
    return AcceptAndRedraw(key);
}

unsigned PlayerSettingsRow::DrawFlag(PlayerOptionFlag field) {
    static constexpr unsigned kTitles[] = {
        0xac148579u, 0x82cd8f92u, 0x969f96a5u, 0xc03f9f19u,
        0x28a690a2u, 0xc93fbfb5u, 0x50e2172bu, 0x89cde1bau
    };
    PublishTitle(kTitles[static_cast<unsigned>(field)]);
    const unsigned index = FreshPlayerIndex();
    // Native holds this label before reading the fresh settings owner/byte.
    auto* const label = static_cast<volatile RowLabel*>(
        static_cast<volatile PlayerSettingsRow*>(this)->row.secondaryElement);
    const unsigned value = PlayerFlag(PlayerAtIndex(index), field);
    const unsigned name = field == PlayerOptionFlag::Field87
                              ? (value != 0u ? 0x2f64ea54u : 0u) + 0x417b25e4u
                              : (value != 0u ? 0xd09b4042u : 0u) + 0x70dfe5c2u;
    return PublishLabel(label, name, name);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005102f0, nfs::frontend::SelectSettingsPlayer);
NFS_DIAGNOSTIC_CODE(0x005102f0, nfs::frontend::SelectSettingsPlayer);
