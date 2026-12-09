#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::camera {
struct __attribute__((may_alias)) CameraStateRecord {
    unsigned char unk_00[0xc4];
    volatile unsigned short wordC4;
    unsigned char unk_c6[0x1da];
    volatile unsigned char armed;
    unsigned char unk_2a1[3];
    volatile unsigned unk_2a4;
    volatile unsigned resetMarker;
    volatile unsigned frameStamp;
    volatile unsigned unk_2b0;

    void Arm();
    void SetWord(unsigned short value);
    CameraStateRecord* CopyFrom(const CameraStateRecord* source);
private:
    void CopyPayload(const CameraStateRecord* source);
};
static_assert(offsetof(CameraStateRecord, wordC4) == 0xc4);
static_assert(offsetof(CameraStateRecord, armed) == 0x2a0);
static_assert(offsetof(CameraStateRecord, frameStamp) == 0x2ac);
static_assert(sizeof(CameraStateRecord) == 0x2b4);

struct __attribute__((may_alias)) CameraKeyedRecord {
    volatile short key;
    unsigned char unk_02[0x22];
};
static_assert(sizeof(CameraKeyedRecord) == 0x24);
struct __attribute__((may_alias)) CameraRecordBanks {
    volatile int normalCount;
    volatile int mode3Count;
    // Records begin at +10 or +10C; native counts are not clamped to storage.
    CameraKeyedRecord* Find(const volatile int& incomingKey);
};

// This receiver is a separate 64-byte matrix, not a CameraStateRecord tail.
struct __attribute__((may_alias)) CameraDirectionSnapshot {
    unsigned words[16];
    float* PublishNormalized() const;
};
static_assert(sizeof(CameraDirectionSnapshot) == 0x40);

void NFS_THISCALL ArmCameraState(CameraStateRecord*);
void NFS_THISCALL SetCameraStateWord(CameraStateRecord*, unsigned short);
CameraKeyedRecord* NFS_THISCALL FindCameraStateRecord(CameraRecordBanks*, int);
CameraStateRecord* NFS_THISCALL CopyCameraStateRecord(CameraStateRecord*, const CameraStateRecord*);
float* NFS_THISCALL PublishCameraDirection(const CameraDirectionSnapshot*);
} // namespace nfs::camera
