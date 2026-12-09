#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {
using CarServiceWord = unsigned __attribute__((may_alias));

// The original constructor borrows these two argument cells until its
// initial payload stores have completed. Only the first cell's low byte is read.
struct __attribute__((may_alias)) CarServiceArguments {
    volatile unsigned char visible;
    unsigned char unk_01[3];
    volatile CarServiceWord distanceBits;
};
static_assert(sizeof(CarServiceArguments) == 8);
static_assert(offsetof(CarServiceArguments, distanceBits) == 4);

// A borrowed service packet, not an owner of its source connection. Padding
// at 69..6B and 73 is deliberately left untouched by initialization.
struct __attribute__((may_alias)) CarServicePacket {
    CarServicePacket* InitializeIncoming(volatile CarServiceArguments&);
    void HidePart(const unsigned* key);
    static unsigned Size();

    void ClearInitialPayload();
    void PublishSource(volatile CarServiceArguments&);
    void SetRemainingDefaults();

    volatile CarServiceWord table;
    volatile CarServiceWord unk_04[16];
    volatile CarServiceWord unk_44;
    volatile CarServiceWord unk_48;
    volatile CarServiceWord unk_4c;
    volatile CarServiceWord unk_50;
    volatile CarServiceWord hiddenParts[3];
    volatile CarServiceWord motionFlags;
    volatile CarServiceWord lightFlags;
    volatile unsigned char visible;
    unsigned char unk_69[3];
    volatile CarServiceWord distanceBits;
    volatile unsigned char flashing;
    volatile unsigned char lampState;
    volatile unsigned char unk_72;
    unsigned char unk_73;
    volatile CarServiceWord unk_74;
    volatile CarServiceWord unk_78;
    volatile CarServiceWord unk_7c;
    volatile CarServiceWord unk_80;
    volatile CarServiceWord unk_84;
    volatile CarServiceWord unk_88;
    volatile CarServiceWord unk_8c;
    volatile CarServiceWord unk_90;
    volatile CarServiceWord unk_94;
    volatile CarServiceWord unk_98;
    volatile CarServiceWord unk_9c;
};
static_assert(sizeof(CarServicePacket) == 0xa0);
static_assert(offsetof(CarServicePacket, unk_44) == 0x44);
static_assert(offsetof(CarServicePacket, unk_50) == 0x50);
static_assert(offsetof(CarServicePacket, hiddenParts) == 0x54);
static_assert(offsetof(CarServicePacket, motionFlags) == 0x60);
static_assert(offsetof(CarServicePacket, lightFlags) == 0x64);
static_assert(offsetof(CarServicePacket, visible) == 0x68);
static_assert(offsetof(CarServicePacket, distanceBits) == 0x6c);
static_assert(offsetof(CarServicePacket, flashing) == 0x70);
static_assert(offsetof(CarServicePacket, lampState) == 0x71);
static_assert(offsetof(CarServicePacket, unk_72) == 0x72);
static_assert(offsetof(CarServicePacket, unk_74) == 0x74);
static_assert(offsetof(CarServicePacket, unk_90) == 0x90);
static_assert(offsetof(CarServicePacket, unk_9c) == 0x9c);

CarServicePacket* NFS_THISCALL ConstructCarServicePacket(
    CarServicePacket*, unsigned char visible, unsigned distanceBits);
void NFS_THISCALL HideCarServicePart(CarServicePacket*, const unsigned* key);
}  // namespace nfs::car
