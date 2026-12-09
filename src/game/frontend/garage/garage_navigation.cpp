#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/frontend/flow/content_mode.h"
#include "game/frontend/garage/garage_selection_detail.h"

namespace nfs::frontend {
void* SelectByName(const char* package, const void* key);
bool PointInBounds_54e760(float x, float y, void* widget);

}

namespace nfs::frontend {
using namespace garage_selection_detail;
namespace {
constexpr unsigned kCarList = 0x46cb7764u;
constexpr unsigned kCategoryList = 0xd276ba2fu;
constexpr unsigned kNextCarRequest = 0x039feffdu;
constexpr unsigned kPreviousCarRequest = 0x0018c32au;
constexpr unsigned kPreviousCategoryRequest = 0x00148cd7u;
constexpr unsigned kNextCategoryRequest = 0x00000704u;
}

void GarageScreen::StepCarFilter(int direction) {
    void* const database = Database();
    if ((At<unsigned char>(database, 0x12c) & 1u) != 0) {
        return;
    }
    if ((At<unsigned>(database, 0x12c) & 0x20u) != 0) {
        return;
    }
    const unsigned heldFilter = carFilter;
    const unsigned high = heldFilter & 0xffff0000u;
    unsigned category = heldFilter & 0xffffu;
    if (::nfs::frontend::ContentMode::Current() == 2) {
        switch (category) {
        case 1:
            category = 4;
            break;
        case 4:
            category = 0x10;
            break;
        case 0x10:
            category = 1;
            break;
        default:
            break;
        }
    } else if (direction == -1) {
        category = category == 1 ? 8 : category >> 1;
    } else if (direction == 1) {
        category = category == 8 ? 1 : category << 1;
    }
    // Keep the DWORD operation: an unchecked left shift can set bit16.
    carFilter = category | high;
    RebuildCars();
    PublishCarDetails();
}

void GarageScreen::PostWheelRequest(unsigned message) {
    const char* const package = Package(this);
    void* const shell = Engine();
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(shell), reinterpret_cast<void*>(message), package, 0);
}

void GarageScreen::StepWheelCar(unsigned message, bool previous) {
    PostWheelRequest(message);
    // The selected row is fresh after the request's callbacks.
    GarageCarRow* const heldRow = selectedCar;
    if (heldRow == nullptr) {
        return;
    }
    auto* const heldLink = reinterpret_cast<GarageRingLink*>(heldRow);
    GarageRingLink* next = previous ? heldLink->previous : heldLink->next;
    if (next == &entries) {
        next = previous ? entries.previous : entries.next;
    }
    if (next == heldLink) {
        return;
    }
    const unsigned currentMode = mode;
    SelectCar(reinterpret_cast<GarageCarRow*>(next), currentMode);
    PublishCarDetails();
}

void GarageScreen::StepWheelCategory(unsigned message, int direction) {
    PostWheelRequest(message);
    StepCarFilter(direction);
}

unsigned char GarageScreen::HandleMouseWheel() {
    float x;
    float y;
    FrontendCursor::ReadPosition(
        &x, &y);
    void* const carList = SelectByName(
        Package(this), reinterpret_cast<const void*>(kCarList));
    if (PointInBounds_54e760(x, y, carList)) {
        float wheel;
        FrontendCursor::ReadWheel(&wheel);
        if (wheel < Global<float>(NFS_AT(sharedFloatZero))) {
            StepWheelCar(kNextCarRequest, false);
        } else if (wheel > Global<float>(NFS_AT(sharedFloatZero))) {
            StepWheelCar(kPreviousCarRequest, true);
        }
        return 1;
    }
    // Reuse the same escaped coordinate cells, read after this second lookup.
    void* const categoryList = SelectByName(
        Package(this), reinterpret_cast<const void*>(kCategoryList));
    if (!PointInBounds_54e760(x, y, categoryList)) {
        return 0;
    }
    float wheel;
    FrontendCursor::ReadWheel(&wheel);
    if (wheel < Global<float>(NFS_AT(sharedFloatZero))) {
        StepWheelCategory(kPreviousCategoryRequest, -1);
    } else if (wheel > Global<float>(NFS_AT(sharedFloatZero))) {
        StepWheelCategory(kNextCategoryRequest, 1);
    }
    return 1;
}
}  // namespace nfs::frontend
