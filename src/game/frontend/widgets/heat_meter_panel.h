#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/heat_meter_panel_numeric.h"
#else

#include <cstddef>
#include "core/original.h"
#include "game/frontend/widgets/heat_level_meter.h"

namespace nfs::frontend {

// Observed prefix; the package and selected images have external lifetimes.
struct __attribute__((may_alias)) HeatMeterPanel {
    union {
        struct {
            unsigned table;
            const char* packageName;
            union { unsigned labelHash; unsigned unk_08; };
            union { unsigned char heldStatePublished; unsigned char unk_0c; };
            union { unsigned char heldStateEnabled; unsigned char unk_0d; };
            unsigned char unk_0e[2];
            HeatLevelMeter meter;
        };
        struct {
            unsigned field_0;
            unsigned char pad_4[4];
            unsigned field_8;
            unsigned char field_c;
            unsigned char field_d;
            unsigned char pad_e[2];
            unsigned field_10;
            unsigned char pad_14[8];
            float field_1c;
            float field_20;
            unsigned field_24;
            unsigned char pad_28[0x34];
            void* field_5c;
        };
    };

    HeatMeterPanel* Initialize(void* package);
    __attribute__((noipa)) void Destroy();
    __attribute__((noipa)) HeatMeterPanel* Delete(const unsigned& flags);
    void Update(void* record, int category, int cost);
    void RefreshLabel();
    void SelectRecordState(unsigned state);
    int PublishRecordState(void* record, unsigned held, unsigned first, unsigned second);

    static HeatMeterPanel* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        InitializeStorage(HeatMeterPanel* panel, void* package);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(HeatMeterPanel* panel);
    static HeatMeterPanel* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DeleteStorage(HeatMeterPanel* panel, unsigned flags);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        UpdateStorage(HeatMeterPanel* panel, void* record, int category, int cost);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        RefreshLabelStorage(HeatMeterPanel* panel);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SelectRecordStateStorage(HeatMeterPanel* panel, unsigned state);
    static int NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        PublishRecordStateStorage(HeatMeterPanel* panel, void* record, unsigned held, unsigned first, unsigned second);

private:
    __attribute__((noipa)) HeatMeterPanel* InitializeArgument(void*& package);
    __attribute__((noipa)) void UpdateArguments(void*& record, const int& category, const int& cost);
    __attribute__((noipa)) int PublishRecordStateArguments(void* record, const unsigned& held,
                                    const unsigned& first, const unsigned& second);
};
static_assert(sizeof(HeatMeterPanel) == 0x60);
static_assert(offsetof(HeatMeterPanel, packageName) == 4);
static_assert(offsetof(HeatMeterPanel, unk_0c) == 0xc);
static_assert(offsetof(HeatMeterPanel, meter) == 0x10);
static_assert(offsetof(HeatMeterPanel, field_1c) == 0x1c);
static_assert(offsetof(HeatMeterPanel, field_20) == 0x20);
static_assert(offsetof(HeatMeterPanel, field_24) == 0x24);
static_assert(offsetof(HeatMeterPanel, field_5c) == 0x5c);
}  // namespace nfs::frontend

#endif
