#pragma once
#include <cstddef>
namespace nfs::camera {
struct __attribute__((may_alias)) CameraReceiverRecord {
    volatile short kind;
    volatile unsigned short turn;
    volatile unsigned basisXWord, basisZWord, basisYWord;
    volatile unsigned short roll;
    unsigned char unknown12[6];
    volatile unsigned short useAcceleration;
};
struct __attribute__((may_alias)) CameraReceiverTuning {
    unsigned char unknown00[0x10];
    float upScale[3];
    unsigned char unknown1C[4];
    float upLow[3];
    unsigned char unknown2C[4];
    float upHigh[3];
    unsigned char unknown3C[4];
    float eyeScale[3];
    unsigned char unknown4C[4];
    float eyeLow[3];
    unsigned char unknown5C[4];
    float eyeHigh[3];
    unsigned char unknown6C[4];
    float lookScale[3];
    unsigned char unknown7C[4];
    float lookLow[3];
    unsigned char unknown8C[4];
    float lookHigh[3];
};
static_assert(offsetof(CameraReceiverRecord, roll) == 0x10);
static_assert(offsetof(CameraReceiverRecord, useAcceleration) == 0x18);
static_assert(offsetof(CameraReceiverTuning, eyeScale) == 0x40);
static_assert(offsetof(CameraReceiverTuning, lookHigh) == 0x90);

}
