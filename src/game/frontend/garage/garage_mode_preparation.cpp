#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/garage_selection_detail.h"
#include "game/frontend/save/memory_card.h"
#include "core/hook.h"

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56dbe0(void*, int);
void* SelectByName(const char*, const void*);
void MarkSubtree(void*);

namespace {
using namespace garage_selection_detail;
// Existing screen-stack packet: ECX receiver and three callee-cleaned words.

void QueueScreenMessage(void* engine, unsigned code, const char* package) {
    static_cast<void>(ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(engine), code, package, 0));
}
}  // namespace

void GarageScreen::QueueModeScreen() {
    using namespace garage_selection_detail;
    void* const session = Database();
    const unsigned flags = At<unsigned>(session, 0x12c);
    unsigned message;
    if (Bit(flags, 15)) {
        void* const profile = At<void*>(session, 0x10);
        message = At<unsigned char>(profile, 0xb0) > 0x0fu
            ? 0x3a12d2f5u : 0x5415e304u;
    } else if (Bit(flags, 2)) {
        message = At<unsigned char>(session) == 2u
            ? 0x2cf6c390u : 0xde511657u;
    } else if (Bit(flags, 3) || Bit(flags, 6)) {
        message = 0x70fbb1e4u;
    } else if (Bit(flags, 5)) {
        message = 0xa936c3a2u;
    } else if ((At<unsigned char>(session, 0x12c) & 1u) != 0) {
        message = 0x5415c3f1u;
    } else {
        return;
    }
    // Native reads the package after the selected branch's profile reads.
    const char* const package = Package(this);
    void* const engine = Engine();
    QueueScreenMessage(engine, message, package);
}

void GarageScreen::ConfigureCareerSelection(void* session) {
    using namespace garage_selection_detail;
    void* const profile = At<void*>(session, 0x10);
    previousCar = At<unsigned>(profile, 0xa8);
    void* const current = Database();
    if (!Bit(At<unsigned>(current, 0x12c), 15)) {
        carFilter = 0x000f0002u;
        return;
    }
    carFilter = 0x000f0001u;
    void* const latest = Database();
    void* const detail = At<void*>(latest, 0x10);
    if (Bit(At<unsigned>(detail, 0xac), 1)) return;

    // Both words are held across the hash callback in 7C28AB..7C28C7.
    const char* const package = Package(this);
    void* const engine = Engine();
    const unsigned message = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B8044)));
    QueueScreenMessage(engine, message, package);
    auto* const memoryCard = Global<MemoryCard*>(NFS_AT(bss_0091CB20));
    memoryCard->BeginLegacySaveScan();
}

void GarageScreen::ConfigurePlayerSelection(void* session) {
    using namespace garage_selection_detail;
    const int heldPlayer = player;
    void* const table = RecordAt_56dbe0(session, 0xb);
    const unsigned key = At<unsigned>(table,
        0x10u + static_cast<unsigned>(heldPlayer) * 4u);
    previousCar = key;

    void* const current = Database();
    if (!Bit(At<unsigned>(current, 0x12c), 5) && key != 0x12345678u &&
        key != str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A1044)))) {
        // Read the fresh player before the fresh session, as at 7C292A/30.
        const int currentPlayer = player;
        void* const latest = Database();
        auto* const cars = static_cast<FEPlayerCarDB*>(
            cFrontendDatabase_GetPlayerCarStable(latest, currentPlayer));
        const auto* const record = FEPlayerCarDB::LookupRecord(cars, key);
        if (record != nullptr) {
            carFilter = (At<unsigned>(record, 0xc) & 0x3fu) | 0x000f0000u;
            return;
        }
    }
    // Native publishes the default only on a failing lookup/filter path.
    carFilter = 0x000f0001u;
}

// 7C2780: the sole constructor caller consumes no return or stack arguments.
void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
GarageScreen::PrepareForMode(GarageScreen* screen) {
    using namespace garage_selection_detail;
    screen->QueueModeScreen();
    const char* const package = Package(screen);
    MarkSubtree(SelectByName(package, reinterpret_cast<const void*>(0x64f6d21fu)));

    void* const session = Database();
    if ((At<unsigned char>(session, 0x12c) & 1u) != 0)
        screen->ConfigureCareerSelection(session);
    else
        screen->ConfigurePlayerSelection(session);

    screen->selectedHandles[0] = 0xffffffffu;
    screen->selectedHandles[1] = 0xffffffffu;
    screen->selectedHandles[2] = 0xffffffffu;
    screen->selectedHandles[3] = 0xffffffffu;
    screen->selectedHandles[4] = 0xffffffffu;
    screen->selectedHandles[5] = 0xffffffffu;
    screen->RebuildCars();
    screen->PublishCarDetails();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007c2780, nfs::frontend::GarageScreen::PrepareForMode);
NFS_DIAGNOSTIC_CODE(0x007c2780, nfs::frontend::GarageScreen::PrepareForMode);
