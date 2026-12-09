#include "game/car/original_data/car_resource_slots.h"
#include "game/frontend/resources/hud_customization_index.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/resources/hud_customization.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::frontend {
void* NFS_THISCALL FindRecord_56ecc0(void*, unsigned);
void* NFS_THISCALL ElementAt_747c00(void*, int);
}
namespace nfs::str { unsigned Hash(const char*); unsigned HashFormatted(const char*, ...); int Format(char*, const char*, ...); }
namespace nfs::memory { int Format_4647e0(char*, int, const char*, ...); }
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
struct CarRecord {
    volatile unsigned identifier;
    unsigned char unk_04[0xc];
    volatile unsigned char partSet;
    unsigned char unk_11[3];
};
static_assert(sizeof(CarRecord) == 0x14);
static_assert(offsetof(CarRecord, partSet) == 0x10);
struct PartRow { short slots[0xcc]; };
static_assert(sizeof(PartRow) == 0x198);
struct CarSelection { CarRecord* record; unsigned table; };

CarSelection SelectCar() {
    const unsigned tracker = At<unsigned>(::nfs::race::PublishedRaceStatus::Address());
    const unsigned initialState = At<unsigned>(NFS_AT(bss_0091CF90));
    const int mode = At<int>(tracker + 0x1964);
    const unsigned owner = At<unsigned>(initialState + 0x10);
    const unsigned table = owner + 0x414u;
    if (mode == 2) {
        const unsigned wanted = At<unsigned>(owner + 0xa8);
        for (unsigned slot = 0; slot < 0xc8u; ++slot) {
            auto* const record = reinterpret_cast<CarRecord*>(table + slot * sizeof(CarRecord));
            if (record->identifier == wanted) return {record, table};
        }
        return {nullptr, table};
    }
    const auto* const gate = reinterpret_cast<const race::RaceParameters*>(At<unsigned>(tracker + 0x1968));
    if (gate == nullptr || gate->ReadFlag(0x2b1f54f6u, 7u) != 0u) return {nullptr, table};
    // The flag callback can change the current player, but not the held table.
    const unsigned state = At<unsigned>(NFS_AT(bss_0091CF90));
    const unsigned player = At<unsigned>(state + 0x18);
    const unsigned identifier = At<unsigned>(state + player * 0x18u + 0x2cu);
    return {static_cast<CarRecord*>(FindRecord_56ecc0(reinterpret_cast<void*>(table), identifier)), table};
}
unsigned ReadAttribute(void* element, unsigned name) {
    using Ask = unsigned NFS_THISCALL(void*, unsigned, int);
    return CodeAt<Ask>(0x00747ac0u)(element, name, 0);
}
unsigned char ReadChannel(void* element, unsigned nameAddress) {
    const unsigned name = str::Hash(reinterpret_cast<const char*>(nameAddress));
    return static_cast<unsigned char>(ReadAttribute(element, name));
}
unsigned FormatPath(char* destination, unsigned index) {
    const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_008A15D4));
    if (destination == HudResourceLoadState::PendingPackageName()) {
        // Retain the accepted port policy for the physical 32-byte shared path.
        return static_cast<unsigned>(memory::Format_4647e0(destination,
            HudResourceLoadState::kPendingPackageNameCapacity, format, index));
    }
    return static_cast<unsigned>(str::Format(destination, format, index));
}
}

void* __attribute__((noipa)) HudCustomization::ResolvePartArguments(volatile unsigned* incoming) {
    const CarSelection car = SelectCar();
    if (car.record == nullptr) return nullptr;
    const unsigned kind = car.record->partSet;
    if (kind > 0x4bu) return nullptr;
    // Integer arithmetic preserves the native row-wrap/null check.
    const unsigned row = car.table + kind * sizeof(PartRow) + 0xfa0u;
    if (row == 0u) return nullptr;
    FindCarRenderRecordIndex(car.record);
    // S4 is unused; S8 is sampled only after the record callback.
    const unsigned column = incoming[1];
    const int elementIndex = At<short>(row + column * 2u);
    return ElementAt_747c00(reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), elementIndex);
}
void* HudCustomization::ResolvePart(unsigned column) {
    volatile unsigned outgoing[2] = {1u, column};
    return ResolvePartArguments(outgoing);
}
unsigned __attribute__((noipa)) HudCustomization::ReadColourArguments(volatile unsigned* incoming) {
    if (incoming[0] != 1u) return 0u;
    const unsigned column = incoming[1];
    void* const element = ResolvePart(column);
    if (element == nullptr) return 0u;
    const unsigned char red = ReadChannel(element, NFS_AT(rdata_008A15D0));
    const unsigned char green = ReadChannel(element, NFS_AT(rdata_008A15C8));
    auto* const greenCell = reinterpret_cast<volatile unsigned char*>(incoming);
    // Native 58C86B publishes green in the low byte of the original S4.
    *greenCell = green;
    const unsigned char blue = ReadChannel(element, NFS_AT(rdata_008A15C0));
    const unsigned lateGreen = *greenCell;
    return 0xff000000u | (static_cast<unsigned>(red) << 16) | (lateGreen << 8) | blue;
}
unsigned HudCustomization::ReadColour(int mode, unsigned column) {
    volatile unsigned outgoing[2] = {static_cast<unsigned>(mode), column};
    return ReadColourArguments(outgoing);
}
unsigned __attribute__((noipa)) HudCustomization::WritePathArguments(volatile unsigned* incoming) {
    const bool customized = incoming[0] == 1u;
    auto& sharedIndex = ::nfs::frontend::HudCustomizationIndex();
    sharedIndex = 0u;
    if (!customized) {
        char* const destination = reinterpret_cast<char*>(incoming[1]);
        const unsigned reply = static_cast<unsigned>(str::Format(destination,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel))));
        return reply & 0xffffff00u;
    }
    void* const element = ResolvePart(0x84u);
    if (element != nullptr) {
        const unsigned name = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008A15F4)));
        sharedIndex = ReadAttribute(element, name);
    }
    const unsigned heldIndex = sharedIndex;
    char* const destination = reinterpret_cast<char*>(incoming[1]);
    const unsigned reply = FormatPath(destination, heldIndex);
    return (reply & 0xffffff00u) | 1u;
}
bool HudCustomization::WritePath(int mode, char* destination) {
    volatile unsigned outgoing[2] = {static_cast<unsigned>(mode), reinterpret_cast<unsigned>(destination)};
    return static_cast<unsigned char>(WritePathArguments(outgoing)) != 0u;
}
}
