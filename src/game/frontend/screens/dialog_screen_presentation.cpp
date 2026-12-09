#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/fedialogscreen.h"
#include "game/frontend/widgets/festring.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SetField24_515b90(void* object, unsigned value);
void SetFlagById_515f20(void* key, unsigned id, unsigned char enable);
void* FindKeyed_585b50(unsigned key);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Retained provider packets: selected node lookups are cdecl2.
// The caption itself remains the variadic format on the direct text path.
using FormatIntoFn = int(const char* screen, unsigned key, const char* format,
                         ...);
using SetValueFn = void(const char* screen, unsigned key, unsigned value);
using SetFlagFn = void(void* screen, unsigned id, unsigned char enable);
using SetField24Fn = void(void* node, unsigned value);
// FindKeyed answers an entry or its sentinel; preserve the unguarded +0x24.
using FindKeyedFn = void*(unsigned key);
using LengthFn = unsigned(const char* text);
// Registry publication retains its native thiscall3/RET12 packet.

void SetValue(const char* screen, unsigned key, unsigned value) {
    ::nfs::CodeAt<SetValueFn>(0x00525220u)(screen, key, value);
}

void ClearText(const char* screen, unsigned key) {
    ::nfs::frontend::FormatPackageText(
        screen, key, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
}

// Take one row's widget out of the picture: its flag down, its subtree marked.
void RetireRow(const char* screen, unsigned id) {
    ::nfs::Named<SetFlagFn>(&::nfs::frontend::SetFlagById_515f20)(const_cast<char*>(screen), id, 0u);
}

void MarkRow(const char* screen, unsigned key) {
    FEObject::HideTree(FEPackage::FindCurrentObjectByHash(screen, key));
}

// Both shape nodes are looked up separately, in publication order.
void PublishShape(const char* screen, unsigned value) {
    ::nfs::Named<SetField24Fn>(&::nfs::frontend::SetField24_515b90)(
        FEPackage::FindCurrentObjectByHash(screen, 0x0d4f4069u, FEObjectKind::Image), value);
    ::nfs::Named<SetField24Fn>(&::nfs::frontend::SetField24_515b90)(
        FEPackage::FindCurrentObjectByHash(screen, 0xfac88427u, FEObjectKind::Image), value);
}

}  // namespace

struct feDialogScreen::Presentation {
    const char* screen;
    char* line;
};

// Native58F720: void thiscall0, RET0. Hold the package and in-place caption
// throughout every callback. The complete width product stays in its phase.
void NFS_THISCALL feDialogScreen::PublishConfiguration(feDialogScreen* self) {
    const Presentation view{static_cast<const char*>(self->field_10), &self->field_34};
    self->PublishCaption(view);
    self->PublishRows(view);
    self->PublishTextFitting(view);
    self->PublishPanelShape(view);
}

void feDialogScreen::PublishCaption(const Presentation& view) {
    const char* const screen = view.screen;
    char* const line = view.line;

    // The top line goes either into a node of its own or straight into the
    // widget, and in the second case the line itself is the format.
    if (field_266 != 0u) {
        reinterpret_cast<FEString*>(
            FEPackage::FindCurrentObjectByHash(screen, 0x1e2640fau, FEObjectKind::Text))
            ->SetConvertedText(line);
    } else {
        ::nfs::frontend::FormatPackageText(screen, 0x1e2640fau, line);
    }
}

void feDialogScreen::PublishRows(const Presentation& view) {
    const char* const screen = view.screen;

    const unsigned reached = At<unsigned>(this, 0x260);
    if (reached == 3u) {
        SetValue(screen, 0xf9363f30u, field_238);
        SetValue(screen, 0xfb8b67d1u, field_240);
        SetValue(screen, 0xfde09072u, field_248);
    } else if (reached == 2u) {
        RetireRow(screen, 0xb8a7c6ceu);
        MarkRow(screen, 0xb8a7c6ceu);
        ClearText(screen, 0xfde09072u);
        SetValue(screen, 0xf9363f30u, field_238);
        SetValue(screen, 0xfb8b67d1u, field_240);
    } else if (reached == 1u) {
        RetireRow(screen, 0xb8a7c6ceu);
        RetireRow(screen, 0xb8a7c6cdu);
        MarkRow(screen, 0xb8a7c6ceu);
        MarkRow(screen, 0xb8a7c6cdu);
        ClearText(screen, 0xfde09072u);
        ClearText(screen, 0xfb8b67d1u);
        SetValue(screen, 0xf9363f30u, field_238);
    } else {
        RetireRow(screen, 0xb8a7c6ccu);
        RetireRow(screen, 0xb8a7c6cdu);
        RetireRow(screen, 0xb8a7c6ceu);
        MarkRow(screen, 0xb8a7c6ccu);
        MarkRow(screen, 0xb8a7c6cdu);
        MarkRow(screen, 0xb8a7c6ceu);
        MarkRow(screen, 0x07f9dca9u);
        ClearText(screen, 0xf9363f30u);
        ClearText(screen, 0xfb8b67d1u);
        ClearText(screen, 0xfde09072u);
    }
}

void feDialogScreen::PublishTextFitting(const Presentation& view) {
    const char* const screen = view.screen;
    char* const line = view.line;

    // How wide the top line comes out, in the units of the entry behind
    // 0x545570C6, and which of the three fittings the screen is told about.
    const long double width =
        static_cast<long double>(
            static_cast<int>(::nfs::CodeAt<LengthFn>(0x00460c50u)(line))) *
        At<float>(::nfs::Named<FindKeyedFn>(&::nfs::frontend::FindKeyed_585b50)(0x545570c6u), 0x24);
    unsigned fitting;
    if (width < NFS_OBJ(rdata_0089B86C, .field_00)) {
        fitting = 0x79b0c1c7u;
    } else if (width < NFS_OBJ(rdata_0089B868)) {
        fitting = 0xa13adcafu;
    } else {
        fitting = 0x792bc959u;
    }
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), fitting, screen, 0);
}

void feDialogScreen::PublishPanelShape(const Presentation& view) {
    const char* const screen = view.screen;

    switch (At<unsigned>(this, 0x234)) {
        case 1u:
        case 4u:
            SetValue(screen, 0x42adb44cu,
                     Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6 ? 0x2bd146d3u : 0x6fd91524u);
            PublishShape(screen, 0x6948e2b3u);
            return;

        case 0u:
        case 2u:
        case 5u:
            SetValue(screen, 0x42adb44cu, 0xdbe419d4u);
            PublishShape(screen, 0x1a7afe27u);
            return;

        case 3u:
            SetValue(screen, 0x42adb44cu, 0x60249a74u);
            PublishShape(screen, 0x39949433u);
            return;

        default:
            return;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058f720, nfs::frontend::feDialogScreen::PublishConfiguration);
NFS_DIAGNOSTIC_CODE(0x0058f720, nfs::frontend::feDialogScreen::PublishConfiguration);
