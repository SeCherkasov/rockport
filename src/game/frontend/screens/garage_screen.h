#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/garage/garage_texture_holder.h"
#include "game/frontend/widgets/heat_level_meter.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) GarageRingLink {
    GarageRingLink* volatile next;
    GarageRingLink* volatile previous;
};
struct __attribute__((may_alias)) GarageWidgetStorage {
    volatile unsigned table;
    unsigned char unk04[0x40];
};

struct __attribute__((may_alias)) GarageCarRow {
    GarageCarRow* next;
    GarageCarRow* previous;
    unsigned handle;
    unsigned char locked;
    unsigned char unk0D[3];
};
static_assert(sizeof(GarageCarRow) == 0x10);

struct __attribute__((may_alias)) GarageScreen {
    BaseScreen base;
    GarageRingLink entries;
    union {
        unsigned char unk34[4];
        GarageCarRow* volatile selectedCar;
    };
    union {
        volatile unsigned entryCount;
        volatile unsigned selectionTick;
    };
    void* volatile widgets[5];
    union {
        unsigned char unk50[0x18];
        volatile unsigned selectedHandles[6];
    };
    union {
        volatile int selected;
        volatile unsigned previousCar;
    };
    GarageTextureHolder textures;
    HeatLevelMeter panel;
    GarageWidgetStorage details[3];
    volatile unsigned char flag1A4;
    volatile unsigned char flag1A5;
    unsigned char unk1A6[2];
    union {
        volatile unsigned mode;
        volatile int player;
    };
    union {
        volatile unsigned word1AC;
        volatile unsigned carFilter;
        volatile unsigned char carFilterLow;
    };
    union {
        volatile unsigned word1B0;
        volatile unsigned pendingAction;
    };

    static GarageScreen* NFS_THISCALL Initialize(GarageScreen*, void* owner);
    static void NFS_THISCALL Destroy(GarageScreen*);
    static GarageScreen* __attribute__((naked, noipa)) Create(void* owner);
    static GarageScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(GarageScreen*, unsigned);

    void HandleMessage(const volatile unsigned* arguments);
    static void NFS_THISCALL PrepareForMode(GarageScreen*);
    void RebuildCars();
    void BuildRewardRows();
    void StepCarFilter(int direction);
    unsigned char HandleMouseWheel();
    int FilterCategory();
    void* SelectedCarRecord();
    void AskTransmission();
    void StartRace(unsigned char mode);
    void SelectCar(GarageCarRow* row, unsigned slot);
    void SelectCarIncoming(GarageCarRow* row, const volatile unsigned* slot);
    void RefreshCarSelection();
    void StepCar(int direction);
    void PublishCarDetails();

private:
    void QueueModeScreen();
    void ConfigureCareerSelection(void* session);
    void ConfigurePlayerSelection(void* session);
    bool MatchesSelectedCar(void* database, GarageCarRow* row);
    void PublishCategoryCaption();
    void ShowEmptyCarPad();
    void PublishSelectedCarPosition();
    void PublishRivalLine(void* table);
    void PublishRivalName(unsigned index);
    void PublishCarLogos(void* record);
    void PublishCareerBalance(void* record);
    void PublishMeasuredCarCount(void* item);
    void PublishBountyLine(void* record);
    void PublishMilestoneLine();
    void PublishIdleLine(void* table, void* record);
    void RefreshCarHeat(void* item);
    struct RivalAttribute;
    static void PublishAttributeRival(void*);
    static void ReleaseRivalAttribute(void*);
    void AppendCar(void* record, unsigned char locked);
    void AppendRewardCar(unsigned handle, unsigned char available);
    void PostWheelRequest(unsigned message);
    void StepWheelCar(unsigned message, bool previous);
    void StepWheelCategory(unsigned message, int direction);
    void AppendUnlockableRewardCars();
    void AppendOptionalRewardCar();
    void AppendBonusRewardCars();
    void RefreshCarFields();
    void ShowNotice(unsigned text);
    void SwitchPackage(unsigned package);
    void PressStart();
    void RestorePreviousCarPreview();
    void PublishSelectedCarPreview();
    void PublishHeldCarPreview(unsigned handle);
    void AnswerTransmission(unsigned char manual, unsigned controller);
    void AcceptCar(void* database, unsigned controller);
    void CancelCar(void* database);
    void ChoosePreviousCar();
    void SellCar();
    void BuyCar(bool makeCurrent);
    void CustomizeCar(void* database);
    void OpenCarFilter(void* database);
    void UpdateCarPreview();
    void AskSellCar(void* database);
    void LeaveGarage(void* database);
    struct Lifetime;
    struct Creation;
    struct ProfileSnapshot;
    static void ConstructStorage(void*);
    static void InitializeStorage(Lifetime&);
    static void ConfigureProfile(GarageScreen*, const ProfileSnapshot&);
    static void EmptyEntries(GarageScreen*);
    static void DestroyStorage(void*);
    static void ReleaseOne(void*);
    static void ReleaseLifetime(void*);
    static void __attribute__((naked, noipa)) CacheWidgets(GarageScreen*, ProfileSnapshot*);
    static void* __attribute__((naked, noipa)) MarkFour(GarageScreen*);
    static void* __attribute__((naked, noipa)) MarkTwo(GarageScreen*);
    static GarageScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
    static GarageScreen* __attribute__((noipa)) DeleteArguments(GarageScreen*, const volatile unsigned char*);
};
static_assert(sizeof(GarageRingLink) == 8);
static_assert(sizeof(GarageWidgetStorage) == 0x44);
#define GARAGE_OFFSET(field, offset) static_assert(offsetof(GarageScreen, field) == offset)
GARAGE_OFFSET(entries, 0x2c);
GARAGE_OFFSET(selectedCar, 0x34);
GARAGE_OFFSET(entryCount, 0x38);
GARAGE_OFFSET(selectionTick, 0x38);
GARAGE_OFFSET(widgets, 0x3c);
GARAGE_OFFSET(selectedHandles, 0x50);
GARAGE_OFFSET(selected, 0x68);
GARAGE_OFFSET(textures, 0x6c);
GARAGE_OFFSET(panel, 0x88);
GARAGE_OFFSET(details, 0xd8);
GARAGE_OFFSET(flag1A4, 0x1a4);
GARAGE_OFFSET(flag1A5, 0x1a5);
GARAGE_OFFSET(mode, 0x1a8);
GARAGE_OFFSET(player, 0x1a8);
GARAGE_OFFSET(word1AC, 0x1ac);
GARAGE_OFFSET(carFilter, 0x1ac);
GARAGE_OFFSET(word1B0, 0x1b0);
GARAGE_OFFSET(pendingAction, 0x1b0);
#undef GARAGE_OFFSET
static_assert(sizeof(GarageScreen) == 0x1b4);

}  // namespace nfs::frontend
