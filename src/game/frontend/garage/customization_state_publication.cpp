#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/customization_state_detail.h"

namespace nfs::frontend::customization_state {

void PublishRide(RideInfo& ride) {
    const char* const package = reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8));
    void* screen = nullptr;
    if (NameExists_516b50(Global<void*>(NFS_AT(publishedFrontendController)), package))
        screen = FieldOfNamed_591e90(package);
    auto* const published = reinterpret_cast<unsigned*>(NFS_AT(bss_009BA088));
    CopyWords(published, &ride, 0xc4);
    Global<unsigned>(NFS_AT(bss_009B9E48)) = 1;
    if (screen != nullptr)
        ::nfs::frontend::GarageMainScreen::SetRideInfo(
            static_cast<::nfs::frontend::GarageMainScreen*>(screen), published, 1);
}

} // namespace nfs::frontend::customization_state

namespace nfs::frontend {
using namespace customization_state;

void CarCustomizeManager::PublishPart(unsigned index, void* item) {
    Store_56f270(Record(this), index, item);
    RideInfo ride;
    RideInfo::Initialize(&ride, 0xffffffffu, 0, 0, 0);
    const unsigned key = CurrentCarKey(this);
    void* const database = CurrentDatabase();
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(database), key,
        0, &ride);
    Fill_56f2b0(Record(this), &ride);
    PublishRide(ride);
}

void CarCustomizeManager::StoreAndPublishPart(unsigned index, void* item) {
    const unsigned arguments[2]{index, reinterpret_cast<unsigned>(item)};
    StoreAndPublishIncoming(arguments);
}

void CarCustomizeManager::StoreAndPublishIncoming(const volatile unsigned* arguments) {
    void* const database = CurrentDatabase();
    const unsigned char handle = CurrentCustomizationIndex(this);
    void* const record = RecordAt_56f100(database, handle);
    // Native 7AF1F1/7AF1F5 read the true incoming words AFTER RecordAt.
    void* const item = reinterpret_cast<void*>(arguments[1]);
    const unsigned index = arguments[0];
    Store_56f270(record, index, item);
    PublishPart(index, item);
}

} // namespace nfs::frontend

namespace nfs::frontend::customization_mode {
unsigned char IsBackRoom() { return customization_state::Global<unsigned char>(NFS_AT(bss_0091D3D0)); }

__attribute__((naked, noipa)) unsigned char IsBackRoomEntry() {
    asm volatile("movb %0, %%al\n\tret" ::
        "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091D3D0))) : "eax");
}

unsigned char IsPerformance() { return customization_state::Global<unsigned char>(NFS_AT(bss_0091D3D1)); }

__attribute__((naked, noipa)) unsigned char IsPerformanceEntry() {
    asm volatile("movb %0, %%al\n\tret" ::
        "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091D3D1))) : "eax");
}

unsigned char IsParts() { return customization_state::Global<unsigned char>(NFS_AT(bss_0091D3D2)); }

__attribute__((naked, noipa)) unsigned char IsPartsEntry() {
    asm volatile("movb %0, %%al\n\tret" ::
        "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091D3D2))) : "eax");
}
}  // namespace nfs::frontend::customization_mode

NFS_BIND_CODE(0x00575b00, nfs::frontend::customization_mode::IsBackRoomEntry);
NFS_DIAGNOSTIC_CODE(0x00575b00, nfs::frontend::customization_mode::IsBackRoomEntry);

NFS_BIND_CODE(0x00575b20, nfs::frontend::customization_mode::IsPerformanceEntry);
NFS_DIAGNOSTIC_CODE(0x00575b20, nfs::frontend::customization_mode::IsPerformanceEntry);

NFS_BIND_CODE(0x00575b40, nfs::frontend::customization_mode::IsPartsEntry);
NFS_DIAGNOSTIC_CODE(0x00575b40, nfs::frontend::customization_mode::IsPartsEntry);
