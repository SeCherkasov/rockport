#include "game/frontend/garage/state_storage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/customize_number_screen.h"
#include "game/frontend/garage/selectable_part_record.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void SetField24_515b90(void*, unsigned);
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
void* NFS_THISCALL FindByKey_7aeb90(void*, const void*);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
}
namespace nfs::sweep37 {
unsigned NFS_THISCALL CustomizationHash_7b5ef0(void*, int, int);
}
namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
using Select = void*(const char*, const void*);
using SetWord = void(void*, unsigned);
using Format = int(const char*, unsigned, const char*, ...);
using Hash = unsigned NFS_THISCALL(void*, int, int);
using Find = void* NFS_THISCALL(void*, const void*);
using Record = void* NFS_THISCALL(void*, unsigned char);
using Element = void* NFS_THISCALL(void*, unsigned, unsigned);
using RefreshGarage = void NFS_THISCALL(void*);
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
void Label(const char* package, unsigned value) {
    Named<SetWord>(&SetField24_515b90)(Named<Select>(&SelectNodeOfKind1_5251a0)(
        package, reinterpret_cast<const void*>(0xd0582febu)), value);
}
struct RefreshState {
    CustomizeNumberScreen* screen;
    NumberPartRecord shaped;
    volatile bool armed = false;
};
void ReleaseRecord(void* payload) {
    auto& state = *static_cast<RefreshState*>(payload);
    if (state.armed) {
        state.armed = false;
        SelectablePartRecord::RestoreBaseTable(state.shaped.table);
    }
}
void RefreshContents(void* payload) {
    auto& state = *static_cast<RefreshState*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(self);
    self->details.RefreshLabel();
    const int category = fields->category;
    NumberPartRecord* const selected = fields->selectedLeft;
    self->details.Update(selected, category, 0);
    if (fields->leftDigit != -1 && fields->rightDigit != -1) {
        FEObject::ShowTree(
            static_cast<FEObject*>(
                Named<Select>(&SelectByName)(
                    fields->base.packageName, reinterpret_cast<const void*>(0x7a8355d9u))));
        auto* const record = static_cast<volatile NumberPartRecord*>(fields->selectedLeft);
        auto* const shaped = static_cast<volatile NumberPartRecord*>(&state.shaped);
        // Only the native initialized fields are copied. Link/padding bytes stay untouched.
        void* const part = record->part;
        const unsigned slot = record->slot;
        shaped->part = part;
        const unsigned key = record->key;
        shaped->slot = slot;
        const unsigned recordKind = record->kind;
        shaped->key = key;
        const unsigned char unk_1c = record->unk_1c;
        shaped->kind = recordKind;
        const unsigned cost = record->cost;
        shaped->unk_1c = unk_1c;
        const unsigned char unk_28 = record->unk_28;
        shaped->table = NFS_AT(rdata_008B7518);
        shaped->cost = cost;
        shaped->unk_28 = unk_28;
        const unsigned flags = record->flags;
        const unsigned kind = flags & 0xfu;
        state.armed = true;
        unsigned shapedFlags = 1;
        if (kind == 2) {
            if ((static_cast<volatile NumberPartRecord*>(fields->selectedRight)->flags & 0xfu) == kind)
                shapedFlags = kind;
        } else if (kind == 3) {
            if ((static_cast<volatile NumberPartRecord*>(fields->selectedRight)->flags & 0xfu) == 3)
                shapedFlags = 3;
        }
        if ((flags & 0x10u) != 0 &&
            (static_cast<volatile NumberPartRecord*>(fields->selectedRight)->flags & 0x10u) != 0)
            shapedFlags |= 0x10u;
        else if ((flags & 0x20u) != 0 &&
                 (static_cast<volatile NumberPartRecord*>(fields->selectedRight)->flags & 0x20u) != 0)
            shapedFlags |= 0x20u;
        shaped->flags = shapedFlags;
        const unsigned held = Named<Hash>(&::nfs::sweep37::CustomizationHash_7b5ef0)(
            Garage(), fields->category, 1);
        self->details.PublishRecordState(&state.shaped, held, 0, 0);
        ::nfs::frontend::FormatPackageText(fields->base.packageName, 0x2a08ba92u, "%$d", static_cast<int>(fields->leftDigit));
        ::nfs::frontend::FormatPackageText(fields->base.packageName, 0x1a88dc05u, "%$d", static_cast<int>(fields->rightDigit));
        static_cast<CarCustomizeManager*>(Garage())->PublishPart(0x71, static_cast<volatile NumberPartRecord*>(fields->selectedLeft)->part);
        static_cast<CarCustomizeManager*>(Garage())->PublishPart(0x72, static_cast<volatile NumberPartRecord*>(fields->selectedRight)->part);
        static_cast<CarCustomizeManager*>(Garage())->PublishPart(0x69, static_cast<volatile NumberPartRecord*>(fields->selectedLeft)->part);
        static_cast<CarCustomizeManager*>(Garage())->PublishPart(0x6a, static_cast<volatile NumberPartRecord*>(fields->selectedRight)->part);
        // The record has an exception credit only, not a normal-path destructor.
        state.armed = false;
        return;
    }
    FEObject::HideTree(
        static_cast<FEObject*>(
            Named<Select>(&SelectByName)(fields->base.packageName, reinterpret_cast<const void*>(0x7a8355d9u))));
    void* const known = Named<Find>(&FindByKey_7aeb90)(Garage(), fields->selectedLeft);
    void* const car = Global<void*>(NFS_AT(carCustomizationStorage, 4));
    void* const world = Global<void*>(NFS_AT(bss_0091CF90));
    void* const database = reinterpret_cast<void*>(reinterpret_cast<unsigned>(At<void*>(world, 0x10)) + 0x414u);
    void* const holder = Named<Record>(&RecordAt_56f100)(database, At<unsigned char>(car, 0x10));
    void* const element = Named<Element>(&ElementForIndex_56f250)(holder,
        FindCarRenderRecordIndex(Global<void*>(NFS_AT(carCustomizationStorage, 4))), 0x71);
    if (element == nullptr) {
        FEObject::ShowTree(
            static_cast<FEObject*>(
                Named<Select>(&SelectByName)(
                    fields->details.packageName, reinterpret_cast<const void*>(0xd0582febu))));
        Label(fields->details.packageName, 0x696ae039u);
    } else if (known != nullptr && At<unsigned>(At<void*>(known, 0xc), 0xc) == 0) {
        FEObject::ShowTree(
            static_cast<FEObject*>(
                Named<Select>(&SelectByName)(
                    fields->details.packageName, reinterpret_cast<const void*>(0xd0582febu))));
        Label(fields->details.packageName, 0x1a777e25u);
    } else {
        FEObject::HideTree(
            static_cast<FEObject*>(
                Named<Select>(&SelectByName)(
                    fields->details.packageName, reinterpret_cast<const void*>(0xd0582febu))));
    }
    ::nfs::frontend::FormatPackageText(fields->base.packageName, 0x2a08ba92u, "-");
    ::nfs::frontend::FormatPackageText(fields->base.packageName, 0x1a88dc05u, "-");
    static_cast<CarCustomizeManager*>(Garage())->RefreshGarage();
}
}  // namespace
void CustomizeNumberScreen::Refresh() {
    RefreshState state;
    state.screen = this;
    platform::RunWithRuntimeCleanup(RefreshContents, ReleaseRecord, &state);
}
}  // namespace nfs::frontend
