#pragma once

#include <cstddef>

namespace nfs::ai {

// Borrowed GroundSupportRequest prefix established by 433080/42B410/4330F0.
// The complete allocation size remains unknown. Unknown bytes are not fields.
struct __attribute__((may_alias)) GroundSupportRequest {
    union { const int* record; unsigned recordBits; };
    void* unk_04;
    union { unsigned vehicleTable; unsigned field_8; };
    void** vehicles;
    union { int vehicleCapacity; unsigned field_10; };
    int vehicleCount;
    unsigned char unk_18[0x50];
    unsigned unk_68;
    union { void* auxiliaryHead; void* field_6c; };
    union { unsigned auxiliaryCount; unsigned field_70; };
    union { unsigned timeLeftBits; float timeLeft; };
    int state;

    GroundSupportRequest* Initialize();
    void Reset();
    void Destroy();

private:
    struct Lifetime;
    static void InitializeParts(void*);
    static void DestroyParts(void*);
    static void ReleasePart(void*);
    static void UnwindParts(void*);
    bool ShouldReleaseVehicles() const;
    void ReleaseVehicles();
    void ReleaseVehicleStorage();
};

static_assert(offsetof(GroundSupportRequest, record) == 0);
static_assert(offsetof(GroundSupportRequest, unk_04) == 4);
static_assert(offsetof(GroundSupportRequest, field_8) == 0x8);
static_assert(offsetof(GroundSupportRequest, vehicles) == 0xc);
static_assert(offsetof(GroundSupportRequest, field_10) == 0x10);
static_assert(offsetof(GroundSupportRequest, vehicleCount) == 0x14);
static_assert(offsetof(GroundSupportRequest, unk_68) == 0x68);
static_assert(offsetof(GroundSupportRequest, field_6c) == 0x6c);
static_assert(offsetof(GroundSupportRequest, field_70) == 0x70);
static_assert(offsetof(GroundSupportRequest, timeLeft) == 0x74);
static_assert(offsetof(GroundSupportRequest, state) == 0x78);

}  // namespace nfs::ai
