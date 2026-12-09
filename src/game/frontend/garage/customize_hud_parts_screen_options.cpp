#include "game/car/parts/car_part_texture_names.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/selectable_part_record.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/customize_hud_parts_screen.h"
#include "game/frontend/garage/carcustomizemanager.h"

#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
int NFS_THISCALL HasAttribute_747a50(void* part, unsigned key);
unsigned char Allowed_576b30(unsigned key);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep37 {
unsigned NFS_THISCALL CustomizationHash_7b5ef0(void* self, int part, int index);
}  // namespace nfs::sweep37

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using SignedWord __attribute__((may_alias)) = int;
template <class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
using Plain = void NFS_THISCALL(void* self);

using Price = unsigned NFS_THISCALL(void* self, int state, int part);
using Allowed = unsigned char(unsigned key);
using Hash = unsigned(const char* text);
using Has = int NFS_THISCALL(void* part, unsigned key);
using Field = void* NFS_THISCALL(void* part, unsigned key,
    void* fallback);
using DeleteEntry = void NFS_THISCALL(void* self, int flags);
using Select = void NFS_THISCALL(void* self, unsigned value);

struct FillState {
    CustomizeHudPartsScreen* screen;
    void* head[2];
    volatile bool armed = false;
};
void ReleaseRows(void* payload) {
    auto& state = *static_cast<FillState*>(payload);
    if (state.armed) {
        state.armed = false;
        reinterpret_cast<::nfs::frontend::SelectablePartList*>(state.head)->Clear();
    }
}
__attribute__((optimize("no-unswitch-loops", "no-thread-jumps")))
void Fill(void* payload) {
    auto& state = *static_cast<FillState*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeHudPartsScreen*>(self);
    void* const catalogue = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
    const char* const carbon = reinterpret_cast<const char*>(NFS_AT(carbonFibreMaterialName));
    const unsigned screenCategory = fields->parts.category;
    unsigned kind = 0u;
    unsigned hash = 0u;
    unsigned category = 0u;
    bool filtered = false;
    bool haveCar = false;
    void* selected = nullptr;

    switch (screenCategory) {
    case 0x101u:
        fields->parts.details.labelHash = 0x6134c218u;
        hash = ::nfs::frontend::customization_mode::IsBackRoom() != 0u ? 0xaf393dbau
                                                         : 0x028c24f6u;
        kind = 0x17u;
        break;
    case 0x104u:
        fields->parts.details.labelHash = 0x04d4a88du;
        hash = ::nfs::frontend::customization_mode::IsBackRoom() != 0u ? 0xf375276eu
                                                         : 0x028f7092u;
        kind = 0x3fu;
        break;
    case 0x105u:
        fields->parts.details.labelHash = 0x61e8f83cu;
        hash = ::nfs::frontend::customization_mode::IsBackRoom() != 0u ? 0x25a4375eu
                                                         : 0x79165861u;
        kind = 0x3eu;
        break;
    case 0x304u:
        fields->parts.details.labelHash = 0xd32729a6u;
        hash = 0x3f23165cu;
        kind = 0x83u;
        break;
    case 0x307u: {
        if (NFS_OBJ(bss_009B9EB0) == 0u) {
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x13fd3296u,
                static_cast<const char*>(fields->parts.menu.base.packageName), 0);
            self->BeginGaugeProbe();
        } else {
            self->ShowHud();
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x8cb81f09u,
                static_cast<const char*>(fields->parts.menu.base.packageName), 0);
        }
        void* const car = NFS_OBJ(carCustomizationStorage, .manager.field_1c0);
        if (car != nullptr) {
            selected = At<void*>(car, 0xc);
            haveCar = true;
        }
        fields->parts.details.labelHash = 0x78980a6bu;
        hash = ::nfs::frontend::customization_mode::IsBackRoom() != 0u ? 0x8ba602fcu
                                                         : 0x028f88bcu;
        kind = 0x84u;
        break;
    }
    case 0x402u:
        fields->parts.details.labelHash = 0xd9228fc6u;
        hash = 0xf8148554u;
        category = 0u;
        filtered = true;
        break;
    case 0x403u:
        fields->parts.details.labelHash = 0x1e8d885fu;
        hash = 0x192d84dau;
        category = 1u;
        filtered = true;
        break;
    case 0x404u:
        fields->parts.details.labelHash = 0x1c619fd8u;
        hash = 0xf7352706u;
        category = 2u;
        filtered = true;
        break;
    case 0x405u:
        fields->parts.details.labelHash = 0x9c1b8935u;
        hash = 0x1223cc89u;
        category = 3u;
        filtered = true;
        break;
    case 0x406u:
        fields->parts.details.labelHash = 0x7956f7b0u;
        hash = 0xbc44bbcbu;
        category = 4u;
        filtered = true;
        break;
    case 0x407u:
        fields->parts.details.labelHash = 0x2d5bff0fu;
        hash = 0x694ca0cau;
        category = 5u;
        filtered = true;
        break;
    case 0x408u:
        fields->parts.details.labelHash = 0x209a9158u;
        hash = 0x1b3a8dd3u;
        category = 6u;
        filtered = true;
        break;
    case 0x409u:
        fields->parts.details.labelHash = 0xcd057d21u;
        hash = 0x1ba508fcu;
        category = 7u;
        filtered = true;
        break;
    default:
        break;
    }

    if (filtered) {
        kind = 0x4du;
        void* const car = NFS_OBJ(carCustomizationStorage, .manager.field_1c0);
        if (car != nullptr) {
            selected = At<void*>(car, 0xc);
            haveCar = true;
        }
    }
    if (!haveCar) {
        selected = CarCustomizeManager::InstalledPart(kind);
    }

    void** const list = state.head;
    void* volatile* const initialHead = list;
    initialHead[0] = list;
    initialHead[1] = list;
    state.armed = true;
    const unsigned collectKind = kind;
    const unsigned wanted = filtered ? category : 0u;
    auto* const partList = reinterpret_cast<SelectablePartList*>(list);
    static_cast<CarCustomizeManager*>(catalogue)->CollectSelectableParts(collectKind, partList, wanted);

    const unsigned fallback = hash;
    unsigned selectedIndex = 0;
    unsigned index = 1;
    while (list[0] != static_cast<void*>(list)) {
        unsigned char* const node = static_cast<unsigned char*>(list[0]);
        void* const next = At<void*>(node, 0x0);
        void* const prev = At<void*>(node, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        const int part = At<SignedWord>(node, 0x10);
        void* const item = node - 4;
        const unsigned price = ::nfs::Named<Price>(&::nfs::sweep37::CustomizationHash_7b5ef0)(
            catalogue, static_cast<int>(fields->parts.category), part);

        if (::nfs::Opaque(filtered)) {
            void* const record = At<void*>(item, 0xc);
            bool keep = false;
            if ((At<unsigned char>(record, 0x5) & 0x1fu) == category) {
                const unsigned high = At<unsigned short>(record, 2);
                const unsigned low = At<unsigned short>(record, 0);
                const unsigned key = (high << 16) | low;
                keep = ::nfs::Named<Allowed>(&::nfs::frontend::Allowed_576b30)(key) != 0u;
            }
            if (!keep) {
                Slot<DeleteEntry>(item, 0x0)(item, 1);
                continue;
            }
        } else {
            void* const record = At<void*>(item, 0xc);
            bool carbonPart = false;
            if (::nfs::Named<Has>(&::nfs::frontend::HasAttribute_747a50)(
                    record, ::nfs::Named<Hash>(&::nfs::str::Hash)(carbon)) != 0) {
                void* const again = At<void*>(item, 0xc);
                carbonPart = ::nfs::CodeAt<Field>(0x00747ac0u)(
                                 again,
                                 ::nfs::Named<Hash>(&::nfs::str::Hash)(carbon),
                                 nullptr) != nullptr;
            }
            if (!carbonPart) {
                hash = fallback;
            } else if (fields->parts.category == 0x104u) {
                hash = ::nfs::frontend::customization_mode::IsBackRoom() != 0u
                           ? 0x2478e136u
                           : 0x68495926u;
            } else if (fields->parts.category == 0x105u) {
                hash = ::nfs::frontend::customization_mode::IsBackRoom() != 0u
                           ? 0xcd6b4e26u
                           : 0xfc618215u;
            }
        }

        const signed char slot = static_cast<signed char>(
            At<unsigned char>(At<void*>(item, 0xc), 0x5) >> 5);
        const int sound =
            CustomizationPartOffers::SelectionStatus(
                reinterpret_cast<const SelectablePartRecord*>(item), 0);
        self->parts.AppendPart(item, hash,
            reinterpret_cast<void*>(static_cast<unsigned>(slot)), nullptr,
            price, static_cast<unsigned char>(sound));
        if (selected != nullptr && At<void*>(item, 0xc) == selected) {
            selectedIndex = index;
        }
        ++index;
    }

    void* const widget = &self->parts.menu.scroller;
    const unsigned pending = NFS_OBJ(bss_009B9E84);
    if (pending != 0u) {
        if (fields->parts.menu.active != 0u) {
            fields->parts.menu.scroller.suspended = 0u;
            fields->parts.menu.selectionPending = 1u;
            fields->parts.menu.selectionRestored = 0u;
            fields->parts.menu.selectionWord = 0u;
        }
        Slot<Select>(widget, 0x40)(widget, pending);
        NFS_OBJ(bss_009B9E84) = 0u;
    } else {
        if (fields->parts.menu.active != 0u) {
            fields->parts.menu.scroller.suspended = 0u;
            fields->parts.menu.selectionPending = 1u;
            fields->parts.menu.selectionRestored = 0u;
            fields->parts.menu.selectionWord = 0u;
        }
        Slot<Select>(widget, 0x40)(
            widget, static_cast<unsigned>(selectedIndex));
    }
    Slot<Plain>(self, 0xc)(self);
    state.armed = false;
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(list)->Clear();
}
}  // namespace
void CustomizeHudPartsScreen::FillOptions() {
    FillState state{this, {nullptr, nullptr}};
    platform::RunWithRuntimeCleanup(Fill, ReleaseRows, &state);
}
}  // namespace nfs::frontend
