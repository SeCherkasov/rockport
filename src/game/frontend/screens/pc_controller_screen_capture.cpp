#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/feobject.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/pc_controller_screen.h"

#include <bit>
#include "core/original.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* AcquireSharedRecord_634370();
void NFS_THISCALL ArmRequest(void*, unsigned, unsigned, unsigned char);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
}
namespace nfs::frontend {
namespace {
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
using Refresh = unsigned NFS_THISCALL(void*);
using Position = unsigned NFS_THISCALL(const void*, const void*);
using Publish = unsigned(void*, unsigned, const char*, unsigned);
struct Division { int quotient; int remainder; };
Division DividePosition(unsigned position, int stride) {
    const int value = std::bit_cast<int>(position - 1u);
    Division result;
    // Preserve native IDIV's zero/overflow faults as well as signed rounding.
    asm volatile("cltd; idivl %3"
        : "=a"(result.quotient), "=&d"(result.remainder)
        : "0"(value), "rm"(stride) : "cc", "memory");
    return result;
}
void* CursorLink(void* cursor) {
    return cursor == nullptr ? nullptr : reinterpret_cast<void*>(reinterpret_cast<unsigned>(cursor) + 4u);
}
unsigned RefreshPart(void* part) {
    void* const table = At<void*>(part, 0);
    return At<Refresh*>(table, 8)(part);
}
void Broadcast(unsigned key) {
    void* const host = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    const unsigned registry = reinterpret_cast<unsigned>(At<void*>(host, 0)) + 0xd8u;
    if (registry == 0) return;
    void* node = At<void*>(reinterpret_cast<void*>(registry), 8);
    while (node != nullptr) {
        static_cast<FEngine*>(At<void*>(host, 0))->QueueMessage(
            reinterpret_cast<void*>(key), nullptr, node, reinterpret_cast<void*>(-4u), nullptr);
        node = At<void*>(node, 4);
    }
}
}

unsigned PCControllerScreen::HighlightSelection() {
    if (IsGamepadOptionsSelected()) return RefreshBindingRows();
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    void* const device = At<void*>(AcquireSharedRecord_634370(), 8);
    void* const second = CursorLink(fields->scroller.selected);
    void* const first = CursorLink(fields->scroller.selected);
    const int stride = fields->scroller.columnStride;
    const int action = DividePosition(CodeAt<Position>(0x0045d3a0u)(&scroller.data, first), stride).quotient;
    const int column = DividePosition(CodeAt<Position>(0x0045d3a0u)(&scroller.data, second), stride).remainder;
    using Highlight = void NFS_THISCALL(void*, unsigned, int, unsigned char);
    CodeAt<Highlight>(0x00628560u)(device, fields->deviceKind, action, column == 0);
    return RefreshBindingRows();
}

unsigned PCControllerScreen::SyncDeviceMode() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    void* const shared = AcquireSharedRecord_634370();
    const unsigned kind = fields->deviceKind;
    static_cast<void>(At<void*>(shared, 8));
    unsigned wanted = 1;
    if (kind == 1 && input::DeviceRegistry::HasRegisteredGamepad()) wanted = 3;
    if (fields->deviceKind == wanted) return wanted;
    fields->deviceKind = wanted;
    SnapshotAndBuildRows();
    return RefreshPart(&scroller);
}

void PCControllerScreen::ToggleBindingCapture() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    if (fields->capturing == 0 && IsGamepadOptionsSelected()) {
        OpenGamepadOptions();
        return;
    }
    void* const first = CursorLink(fields->scroller.selected);
    const int firstStride = fields->scroller.columnStride;
    const int action = DividePosition(CodeAt<Position>(0x0045d3a0u)(&scroller.data, first), firstStride).quotient;
    void* const second = CursorLink(fields->scroller.selected);
    const int secondStride = fields->scroller.columnStride;
    const unsigned char primary = DividePosition(CodeAt<Position>(0x0045d3a0u)(&scroller.data, second), secondStride).remainder == 0;
    if (fields->capturing != 0) {
        fields->capturing = 0;
        RefreshBindingRows();
        // The native close arm uses the data-ring interior, not the scroller.
        RefreshPart(&scroller.data);
        Broadcast(0x9b2ba546);
        Broadcast(0x8cb81f09);
        return;
    }
    fields->capturing = 1;
    void* const shared = AcquireSharedRecord_634370();
    const unsigned kind = fields->deviceKind;
    void* const device = At<void*>(shared, 8);
    ArmRequest(device, kind, static_cast<unsigned>(action), primary);
    void* const hashPackage = const_cast<char*>(fields->base.packageName);
    const unsigned hash = input::ActionBindingTable::NameHash(static_cast<unsigned>(action));
    ::nfs::frontend::language::SetObjectTextKey(hashPackage, 0xb2d837b0, hash);
    void* const selected = fields->scroller.selected;
    void* const package = const_cast<char*>(fields->base.packageName);
    ::nfs::frontend::FormatPackageText(package, 0x3bbe5e51,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), reinterpret_cast<unsigned>(selected) + 0x18u);
    Broadcast(0xd707ae8d);
    Broadcast(0x13fd3296);
}

unsigned PCControllerScreen::RefreshDeviceFooter() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    scroller.Refresh();
    void* const device = At<void*>(AcquireSharedRecord_634370(), 8);
    if (!input::DeviceRegistry::HasRegisteredGamepad()) {
        const char* const name = fields->base.packageName;
        if (name != nullptr) {
            void* const owner = LookupName(*reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)), name);
            if (owner != nullptr) {
                void* const entry = FindByMatcher(owner, reinterpret_cast<const void*>(0x8a41f5b9u));
                if (entry != nullptr) {
                    void* const child = static_cast<::nfs::frontend::FEObject*>(entry)->FindScript(reinterpret_cast<const void*>(0x16a259u));
                    if (child != nullptr) {
                        static_cast<::nfs::frontend::FEObject*>(entry)->MakeScriptCurrent(child, 0);
                        At<unsigned>(child, 0x10) = 0;
                    }
                }
            }
        }
    } else {
        void* const profile = At<void*>(*reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90)), 0x10);
        const unsigned key = At<unsigned char>(profile, 0x84) != 0 ? 0x417b2604u : 0x70dfe5c2u;
        const unsigned value = ::nfs::frontend::FindOrFallback(key);
        void* const package = const_cast<char*>(fields->base.packageName);
        const unsigned format = ::nfs::frontend::FindOrFallback(0x3df9961b);
        ::nfs::frontend::FormatPackageText(package, 0x52cc164a, reinterpret_cast<const char*>(format), value);
    }
    const unsigned kind = fields->deviceKind;
    void* const package = const_cast<char*>(fields->base.packageName);
    using DeviceName = const char* NFS_THISCALL(void*, unsigned);
    const char* const text = CodeAt<DeviceName>(0x00628c60u)(device, kind);
    return ::nfs::frontend::FormatPackageText(package, 0x4e11cf90,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), reinterpret_cast<unsigned>(text));
}
}  // namespace nfs::frontend
