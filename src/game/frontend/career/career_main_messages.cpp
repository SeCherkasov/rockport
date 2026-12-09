#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/frontend/career/career_main_detail.h"

namespace nfs::frontend {
using namespace career_main_detail;
namespace {
constexpr unsigned kCancel = 0x1265ECE9u;
constexpr unsigned kEnterCareer = 0xD05FC3A3u;
constexpr unsigned kSelectOption = 0xE1FDE1D1u;
constexpr unsigned kReturnToGarage = 0x911AB364u;
}
void CareerMainScreen::PrepareSelectedRace() {
    if (Global<unsigned char>(NFS_AT(bss_00926126)) == 0) {
        race::RaceDatabase* const held = Database();
        auto* const event = static_cast<race::RaceParameters*>(held->FindByEventHash(
            HashString(Text(NFS_AT(version16p2p1Token)))));
        using Completed = unsigned char NFS_THISCALL(void*, void*, int);
        if (CodeAt<Completed>(0x005dca70u)(held, Pointer(event->EventHash()), 2) == 0) {
            const char* name = Text(NFS_AT(version16p2p1Token));
            if (Global<unsigned char>(NFS_AT(bss_00926126)) == 0) name = Database()->NextDDayRace();
            race::RaceDatabase* const lookup = Database();
            auto* const source = static_cast<race::RaceParameters*>(lookup->FindByEventHash(HashString(name)));
            auto* const made = race::RaceDatabase::CreateCustomRace(Database(), source);
            Database()->SelectCurrentRace(made, 2);
            race::RaceDatabase::RetireCustomRace(Database(), made);
        }
    }
    Dispatch_56c5b0();
    At<unsigned>(World(), 0x12C) |= 1u;
}
void CareerMainScreen::ReturnToGarage(volatile unsigned& message, volatile unsigned& first,
                                    volatile unsigned& second, volatile unsigned& third) {
    if (static_cast<volatile CareerMainScreen*>(this)->menu.pendingMessage != kReturnToGarage) return;
    FEManager::Current()->SetGarageType(1);
    At<unsigned>(World(), 0x12C) &= ~1u;
    if (Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) == 0) {
        third = 0;
        second = 0;
        first = 0;
        message = NFS_AT(rdata_0089AE54);
        ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(message), Pointer(first), Pointer(second), static_cast<char>(third));
    } else {
        At<unsigned>(World(), 0x12C) |= 0x100u;
        const char* const package = Package(this);
        ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(const_cast<char*>(package)), nullptr, nullptr, 0);
    }
}
void CareerMainScreen::HandleMessage(volatile unsigned& message, volatile unsigned& first,
                                     volatile unsigned& second, volatile unsigned& third) {
    const unsigned key = message;
    menu.HandleMessage(key, Pointer(first), second, third);
    switch (key) {
    case kCancel: {
        // Existing garage selection boundary: no additional owner policy here.
        void* const garage = CodeAt<void*()>(0x007a1fa0u)();
        CodeAt<void NFS_THISCALL(void*, int)>(0x007a94c0u)(garage, 0);
        break;
    }
    case kEnterCareer:
        PrepareSelectedRace();
        break;
    case kSelectOption:
        ReturnToGarage(message, first, second, third);
        break;
    default:
        break;
    }
}
}  // namespace nfs::frontend
