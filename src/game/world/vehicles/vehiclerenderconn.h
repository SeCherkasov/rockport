#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// Base render-view lifetime: registered address token +11, attributes +14,
// connection reference +30 and optional collider +64. Native scalar deletion
// releases 0x70 bytes; derived render connections retain their larger storage.
// Existing field spellings remain for adjacent accepted consumers. Lifecycle
// code uses its own named, offset-checked view without changing this layout.
struct VehicleViewArguments;
struct VehicleLoadArguments;

struct VehicleRenderConn {
    unsigned field_0;
    unsigned char pad_4[0x28];
    int field_2c;
    unsigned char pad_30[0x4];
    unsigned char* field_34;
    unsigned char pad_38[0x24];
    unsigned field_5c;
    unsigned char field_60;
    unsigned char pad_61[0x7];
    unsigned field_68;

    static VehicleRenderConn* Initialize(void* storage, void* source, int index);
    static VehicleRenderConn* InitializeIncoming(void* storage,
        const volatile VehicleViewArguments& incoming);
    // Resource loading owns the ride, its composite slot and pending loader.
    bool Load(void* target, int mode, unsigned post, void* record);
    bool LoadIncoming(const volatile VehicleLoadArguments& incoming);
    void Unload();
    void StartLoading(unsigned post);
    void StartLoadingIncoming(volatile unsigned& postOrEvent);
    void CompleteLoading(void* model);
    bool ReceivesRainFrom(void* view);
    unsigned HasRainInViews();
    void Destroy();
    VehicleRenderConn* DeleteIncoming(const volatile unsigned char& flags);

private:
    void ReserveCompositeSlot();
    static void InitializeBody(void*);
    static void DestroyBody(void*);
    static void ReleaseLifetimeStage(void*);
    static void FinishLifetime(void*);
};

static_assert(offsetof(VehicleRenderConn, field_0) == 0x0);
static_assert(offsetof(VehicleRenderConn, field_2c) == 0x2c);
static_assert(offsetof(VehicleRenderConn, field_34) == 0x34);
static_assert(offsetof(VehicleRenderConn, field_5c) == 0x5c);
static_assert(offsetof(VehicleRenderConn, field_60) == 0x60);
static_assert(offsetof(VehicleRenderConn, field_68) == 0x68);

}  // namespace nfs::world
