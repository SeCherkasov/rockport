#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/frontend/garage/customize_screen.h"
#include "game/frontend/garage/customize_main_screen.h"
#include "game/frontend/garage/player_car_database_snapshot.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Plain = void NFS_THISCALL(void*);
using Count = int NFS_THISCALL(void*);
using NamedEntry = void*(const char*);
using ResetEntry = void NFS_THISCALL(void*, int);
using BitIndex = int(unsigned);
using Bind = void NFS_THISCALL(void*, int, int);
using Query = unsigned char NFS_THISCALL(void*);
using Dispatch = void();
using Show = void(const char*, const char*, unsigned, unsigned, unsigned, unsigned);
using Word __attribute__((may_alias)) = unsigned;

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
void* UnlockList() { return &::nfs::frontend::CareerMarkerRecords(); }
const char* EntryName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8));
}
}  // namespace

void CustomizeMainScreen::HandleMessage(unsigned message, unsigned first,
                                        unsigned second, unsigned third) {
    HandleMessageArguments(message, first, second, third);
}

void CustomizeMainScreen::HandleMessageArguments(
    const unsigned& messageArgument, const unsigned& firstArgument,
    const unsigned& secondArgument, const unsigned& thirdArgument) {
    auto* const fields = static_cast<volatile CustomizeMainScreen*>(this);
    void* world = Global<void*>(NFS_AT(bss_0091CF90));
    const unsigned second = static_cast<const volatile unsigned&>(secondArgument);
    const unsigned char flags = At<unsigned char>(world, 0x12c);
    const unsigned message = static_cast<const volatile unsigned&>(messageArgument);
    unsigned char marker = Global<unsigned char>(NFS_AT(bss_009B9E8D));
    if (((flags & 1u) == 0 && marker == 0) || message != 0x911ab364u) {
        const unsigned third = static_cast<const volatile unsigned&>(thirdArgument);
        const unsigned first = static_cast<const volatile unsigned&>(firstArgument);
        reinterpret_cast<CustomizeScreen*>(this)->HandleMessage(message, first, second, third);
        world = Global<void*>(NFS_AT(bss_0091CF90));
        marker = Global<unsigned char>(NFS_AT(bss_009B9E8D));
    }
    switch (message) {
    case 0x34dc1becu: {
        const int count = marker != 0 ? 1 : CodeAt<Count>(0x0058ae50u)(UnlockList());
        if (count > fields->pendingUnlocks) {
            ToggleGarageMode();
        }
        fields->pendingUnlocksWord = 0;
        return;
    }
    case 0x1265ece9u: {
        void* const entry = CodeAt<NamedEntry>(0x00591e90u)(EntryName());
        CodeAt<ResetEntry>(0x007a94c0u)(entry, 0);
        const unsigned char mode = ::nfs::frontend::customization_mode::IsBackRoom();
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        const char* const package = fields->menu.base.packageName;
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(engine), mode != 0 ? 0xa1caff8du : 0x005c01c5u,
            package, 0);
        return;
    }
    case 0x911ab364u: {
        if ((At<unsigned char>(world, 0x12c) & 1u) != 0 || marker != 0) {
            if (::nfs::frontend::customization_mode::IsBackRoom() != 0) {
                ToggleGarageMode();
                return;
            }
            const char* const package = fields->menu.base.packageName;
            void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(engine), 0x6d5d86a1u, package, 0);
            void* const entry = CodeAt<NamedEntry>(0x00591e90u)(EntryName());
            At<Word>(entry, 0x88) = 0xffffffffu;
            const int index = CodeAt<BitIndex>(0x00572ff0u)(second);
            void* const current = Global<void*>(NFS_AT(bss_0091CF90));
            CodeAt<Bind>(0x0056dba0u)(current, 0, index);
            void* const updated = Global<void*>(NFS_AT(bss_0091CF90));
            if (!PlayerCarDatabaseSnapshot::ConsumeDifference(
                    reinterpret_cast<PlayerCarDatabaseSnapshot*>(updated))) {
                void* const state = Global<void*>(NFS_AT(bss_0091CB20));
                At<unsigned char>(state, 0x2b) = 1;
            }
            Global<unsigned char>(NFS_AT(publishedGarageRideFlag)) = 0;
            CodeAt<Dispatch>(0x0056c5b0u)();
            static_cast<CarCustomizeManager*>(Garage())->ReleaseAttachedPreview();
            return;
        }
        const char* const package = fields->menu.base.packageName;
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0x6d5d86a1u, package, 0);
        static_cast<CarCustomizeManager*>(Garage())->ReleaseAttachedPreview();
        return;
    }
    case 0xc519bfc4u: {
        if ((At<unsigned char>(world, 0x12c) & 1u) != 0) {
            if (marker == 0) {
                if (CodeAt<Count>(0x0058ae50u)(UnlockList()) == 0) {
                    return;
                }
                world = Global<void*>(NFS_AT(bss_0091CF90));
                marker = Global<unsigned char>(NFS_AT(bss_009B9E8D));
            }
            if ((At<unsigned char>(world, 0x12c) & 1u) == 0 && marker == 0) {
                return;
            }
        } else if (marker == 0) {
            return;
        }
        if (::nfs::frontend::customization_mode::IsBackRoom() != 0) {
            return;
        }
        void* const ride = NFS_OBJ(carCustomizationStorage, .manager.field_4);
        if (FindCarRenderRecordIndex(ride) == 0x29) {
            return;
        }
        fields->pendingUnlocksWord = 0;
        if (MarkerRecordBank(UnlockList()).Contains(4, 0) != 0 &&
            attrib::JunkmanSlotOperations::HasPart(
                reinterpret_cast<attrib::CollectionHandle*>(NFS_AT(carCustomizationStorage, 8)), 5) == 0) {
            fields->pendingUnlocksWord = fields->pendingUnlocksWord + 1u;
        }
        if (MarkerRecordBank(UnlockList()).Contains(3, 0) != 0 &&
            attrib::JunkmanSlotOperations::HasPart(
                reinterpret_cast<attrib::CollectionHandle*>(NFS_AT(carCustomizationStorage, 8)), 6) == 0) {
            fields->pendingUnlocksWord = fields->pendingUnlocksWord + 1u;
        }
        if (fields->pendingUnlocks > 0) {
            const char* const package = fields->menu.base.packageName;
            CodeAt<Show>(0x00598a60u)(package,
                reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 2,
                0x417b2601u, 0x34dc1becu, 0x003b3e83u);
        } else {
            ToggleGarageMode();
        }
        return;
    }
    default:
        return;
    }
}
}  // namespace nfs::frontend
