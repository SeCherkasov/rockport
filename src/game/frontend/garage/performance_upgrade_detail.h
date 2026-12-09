#pragma once
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/performance_upgrade_screen.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::attrib {
bool BlendJunkmanTuning_67c570(void*, float*);
float NFS_THISCALL JunkmanTuningComponent_7af220(void*, unsigned, unsigned char);
}


namespace nfs::str {
unsigned HashFormatted(const char*, ...);
}


namespace nfs::sweep04 {
bool NFS_THISCALL TestFlagBit_7a4cd0(void*, unsigned);
}

namespace nfs::render {
void* GetTextureInfo_503400(unsigned, int, int);
}

namespace nfs::frontend {
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
void* NFS_THISCALL FindByKey_7aeb90(void*, const void*);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
bool NFS_THISCALL IsInductionOne_7afae0(void*);
void ClearSubtree(void*);
void MarkSubtree(void*);
void PublishField_515c00(void*, unsigned);
void SetField24_515b90(void*, unsigned);

namespace performance_upgrade_detail {
using FloatWord __attribute__((may_alias)) = unsigned;
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(base))+offset);
}

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Fn*>(table, offset);
}

inline volatile PerformanceUpgradeScreen* View(PerformanceUpgradeScreen* screen) {
    return screen;
}

inline void* Package(PerformanceUpgradeScreen* screen) {
    return const_cast<char*>(View(screen)->parts.menu.base.packageName);
}

inline void* Menu() {
    return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
}

inline void* Car() {
    return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage, 8));
}

inline void* CarState() {
    return Global<void*>(NFS_AT(carCustomizationStorage, 4));
}

inline void* Game() {
    return Global<void*>(NFS_AT(bss_0091CF90));
}

inline void* Engine() {
    return Global<void*>(NFS_AT(publishedFrontendController));
}

inline void* CarOwner() {
    return static_cast<unsigned char*>(At<void*>(Game(), 0x10))+0x414;
}

inline void* CarRecord() {
    return RecordAt_56f100(CarOwner(), At<unsigned char>(CarState(), 0x10));
}

inline int CarRank() {
    return FindCarRenderRecordIndex(CarState());
}

inline int WrappedLevel(int level, int bonus, int maximum) {
    return __builtin_bit_cast(int, static_cast<unsigned>(level)+static_cast<unsigned>(bonus)-static_cast<unsigned>(maximum));
}

inline int LevelBonus(int kind) {
    switch (static_cast<unsigned>(kind)) {
        case 0:
        case 2:
        case 5:
        case 6:
            return 3;
        case 1:
        case 3:
        case 4:
            return 4;
        default:
            return -1;
    }
}

inline void RefreshSlot(PerformanceUpgradeScreen* screen) {
    Slot<void NFS_THISCALL(void*)>(screen, 0xc)(screen);
}

inline void* Selected(PerformanceUpgradeScreen* screen) {
    return Slot<void* NFS_THISCALL(void*)>(screen, 0x14)(screen);
}

inline void PostPackage(PerformanceUpgradeScreen* screen, unsigned message) {
    void* const package = Package(screen);
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), message,
        static_cast<const char*>(static_cast<const void*>(package)), 0);
}

inline void AppendOption(PerformanceUpgradeScreen* screen, PerformanceUpgradeOption* option, int number, void* swatch, unsigned extra) {
    AddItem_7b1740(screen, reinterpret_cast<unsigned>(option), 0xb8c8c0d4u, reinterpret_cast<void*>(number), nullptr, reinterpret_cast<unsigned>(swatch), extra);
}

inline void MarkOption(PerformanceUpgradeOption* option, unsigned bits) {
    At<unsigned>(option, 0x20) = (At<unsigned>(option, 0x20)&0xfu)|bits;
}

inline unsigned Rejects(PerformanceUpgradeOption* option) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*)>(0x007aeca0u)(Menu(), option);
}

inline void InitOption(PerformanceUpgradeOption* option, int kind, unsigned char junkman, int level = 7) {
    volatile auto* const row = option;
    row->table = NFS_AT(rdata_008B7518);
    row->record = nullptr;
    row->index = 0;
    row->level = level;
    row->kind = kind;
    row->special = 1;
    row->state = 1;
    row->unk_24 = 0;
    row->junkman = junkman;
}

inline PerformanceUpgradeOption* NewOption(int kind) {
    auto* const row = static_cast<PerformanceUpgradeOption*>(memory::runtime::Allocate(sizeof(PerformanceUpgradeOption)));
    if (row != nullptr)
        InitOption(row, kind, 1);
    return row;
}

inline void* FindIcon(PerformanceUpgradeScreen* screen, unsigned hash) {
    return FEPackage::FindCurrentObjectByHash(static_cast<const char*>(Package(screen)), hash);
}

inline void RefreshGauge(TwoStageSlider& gauge) {
    Slot<void NFS_THISCALL(void*)>(&gauge, 0x24)(&gauge);
}

inline unsigned BlendedWord(int index) {
    float values[3] = {
        0, 0, 0
    };
    attrib::BlendJunkmanTuning_67c570(Car(), values);
    return At<FloatWord>(values, static_cast<unsigned>(index)*4u);
}
}
using namespace performance_upgrade_detail;
} // namespace nfs::frontend
