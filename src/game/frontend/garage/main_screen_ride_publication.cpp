#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/garage/garage_car_preview.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::frontend {
void PublishField_515c00(void*, unsigned);
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// 0x00515E20 FEngSNPrintf -- cdecl, variadic.
using Format7a93e0Fn = int(char* buffer, int size, const char* format, ...);
// 0x005AF1C0 FEHashUpper -- cdecl, one stack word.
using HashUpper7a93e0Fn = unsigned(const char* text);
// 0x00515C00 FEngSetLanguageHash -- cdecl, two stack words.
using SetHash7a93e0Fn = void(void* object, unsigned hash);
}  // namespace

// 7A93E0 keeps its source cell and title buffer alive for the complete operation.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL GarageMainScreen::SetRideInfo(
    GarageMainScreen* self, unsigned* car, int /*unused*/) {
    const unsigned source = reinterpret_cast<unsigned>(car);
    self->CaptureAndInvalidateRide(car, &source);
    char text[0x20];
    self->PublishRideTitle(car, text);
}

void GarageMainScreen::CaptureAndInvalidateRide(
    unsigned* car, const volatile unsigned* source) {
    static_cast<GarageCarPreviewSession*>(At<void*>(this, 0x2c))->Capture(source);
    void* const viewer = At<void*>(this, 0x2c);
    At<int>(this, 0x54) = 0;
    if (At<unsigned char>(viewer, 0x621) != 0 &&
        At<unsigned>(viewer, 0x310) != *car) {
        void* const model = At<void*>(this, 0x34);
        if (model != nullptr) {
            At<int>(model, 0x574) = 0;
        }
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0xa05a328eu, nullptr, 0);
    }
}

void GarageMainScreen::PublishRideTitle(unsigned* car, char* text) {
    ::nfs::Named<Format7a93e0Fn>(&::nfs::str::FormatIgnoringSize)(
        text, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_008B7500)),
        Global<char*>(NFS_AT(bss_009B09D8)) + *car * 0xd0u);
    const unsigned hash =
        ::nfs::Named<HashUpper7a93e0Fn>(&::nfs::str::HashUpperUnsigned)(text);
    ::nfs::Named<SetHash7a93e0Fn>(&::nfs::frontend::PublishField_515c00)(At<void*>(this, 0x64), hash);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a93e0, nfs::frontend::GarageMainScreen::SetRideInfo);
NFS_DIAGNOSTIC_CODE(0x007a93e0, nfs::frontend::GarageMainScreen::SetRideInfo);
