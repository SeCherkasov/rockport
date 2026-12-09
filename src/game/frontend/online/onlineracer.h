#pragma once

#include "core/original.h"

#include <cstddef>
#include <cstdint>

namespace nfs::frontend {

// OnlineRacer, as its methods read it. Offsets are from the bodies at
// 0x00754CF0 and the slot constructor 0x00760B20. This runtime layout
// supplies no bounds for unchecked indices or reached pointees.
struct __attribute__((may_alias)) OnlineRacer {
    union {
        unsigned char pad_0[0xf68];
        struct {
            unsigned char unk_000[0xef4];
            volatile unsigned recordedPositionWords[3];
            unsigned char unk_f00[0x68];
        };
    };
    // 0x0074D510 stores its description argument here.
    void* field_f68;
    // 0x0074D510 initializes these pointers; 0x00760700 publishes the map.
    void* field_f6c;
    unsigned char pad_f70[0xf90 - 0xf70];
    void* field_f90;
    unsigned char pad_f94[4];
    // 0x00754A80 stores the elapsed timestamp here.
    unsigned field_f98;
    // 0x0074D510 initializes these bytes; 0x0075E210/0x00734C40 use them.
    unsigned char field_f9c;
    unsigned char field_f9d;
    unsigned char field_f9e;
    unsigned char pad_f9f[0xfa4 - 0xf9f];
    // 0x00741690 writes the car key DWORD and customization BYTE.
    unsigned field_fa4;
    unsigned char field_fa8;
    unsigned char pad_fa9[3];
    // 0x00741725 copies 0x66 DWORDs; 0x00741761 writes 0x198 bytes.
    unsigned field_fac[0x66];
    union { int field_1144; int sessionMode; };
    unsigned char field_1148;
    unsigned char field_1149;
    union __attribute__((packed)) {
        unsigned char pad_114a[0x1154 - 0x114a];
        struct __attribute__((packed)) {
            unsigned char unk_114a[0x1150 - 0x114a];
            unsigned sessionTag;
        };
    };
    // 0x00735C10 and 0x00735B30 read this record byte.
    unsigned char field_1154;
    union { unsigned char pad_1155; unsigned char retainAfterRace; };
    // 0x00734F80 copies four DWORDs. String callers remain unchecked.
    union __attribute__((packed)) {
        char text[16];
        unsigned words[4];
    } field_1156;
    union __attribute__((packed)) {
        unsigned char pad_1166[0x1228 - 0x1166];
        struct __attribute__((packed)) {
            unsigned char unk_1166[0x1170 - 0x1166];
            unsigned modeTag;
            unsigned char unk_1174[0x1228 - 0x1174];
        };
    };
    // 0x00741CA0/0x00741D40 read this DWORD player state.
    unsigned field_1228;
    // 0x00735110 clears eight DWORDs; 0x00741780 reads sixteen WORDs.
    union {
        unsigned short halfwords[16];
        unsigned words[8];
        unsigned counterWords[8];
    } field_122c;
    unsigned char pad_124c[0x1254 - 0x124c];
    union { uint32_t field_1254; unsigned modeTwoTimerA; };
    union { uint32_t field_1258; unsigned modeTwoTimerB; };
    // 0x00735C10 stores its truncated deadline DWORD here.
    int field_125c;
    // 0x00735040 writes DWORD0; 0x00754FD0 stores an x87 FLOAT.
    union { unsigned field_1260; unsigned modeTwoClockWord; };
    union { float field_1264; float timeRemaining; };

    static float NFS_THISCALL ReadTimeRemaining(const OnlineRacer*)
        __asm__("nfs_read_online_racer_time_remaining");

    // Release the recorder mutex and recursively owned child map.
    static void NFS_THISCALL Destroy(void* self);
    // Distinct native scalar-delete entries retain their original allocators.
    static void* NFS_THISCALL DeleteRuntime(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteHeap(void* self, unsigned flags);

    // Copy the recorded position under its mutex; retain the native unlock reply.
    unsigned CopyPosition(void* destination);
    static unsigned NFS_THISCALL CopyPositionEntry(OnlineRacer*, void*)
        __attribute__((naked, noipa));

    // Capture one vehicle record and refresh the recursively observed child set.
    // Native receiver is the existing recorder prefix; child allocation is 0xFA4.
    static void NFS_THISCALL CaptureVehicle(void* self, void* source);

    struct __attribute__((may_alias)) ModeArguments {
        volatile int mode;
        volatile unsigned tag;
    };
    void SetSessionModeAndTag(ModeArguments& arguments);
    static void NFS_THISCALL ModeAndTagEntry(void* self, int mode, unsigned tag);

private:
    static unsigned CopyPositionBorrowed(OnlineRacer*, const volatile unsigned& destination)
        __attribute__((noipa, force_align_arg_pointer));
    void ArmModeTwoTimers();
};

static_assert(offsetof(OnlineRacer, recordedPositionWords) == 0xef4);
static_assert(offsetof(OnlineRacer, field_f90) == 0xf90);
static_assert(offsetof(OnlineRacer, field_1144) == 0x1144);
static_assert(offsetof(OnlineRacer, field_1148) == 0x1148);

}  // namespace nfs::frontend

static_assert(offsetof(nfs::frontend::OnlineRacer, field_fa4) == 0xfa4);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_fa8) == 0xfa8);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_1228) == 0x1228);

static_assert(offsetof(nfs::frontend::OnlineRacer, field_1149) == 0x1149);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_1154) == 0x1154);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_122c) == 0x122c);
static_assert(sizeof(nfs::frontend::OnlineRacer::field_122c) == 0x20);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_1254) == 0x1254);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_1258) == 0x1258);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_125c) == 0x125c);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_1260) == 0x1260);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_1264) == 0x1264);

namespace nfs::frontend {
// 0x00740FA0 scales an unchecked DWORD index; this grants no array bound.
inline unsigned short& OnlineRacerCounterUnchecked(void* self, unsigned index) {
    return *reinterpret_cast<unsigned short*>(reinterpret_cast<unsigned>(self) +
                                             index * 2u + offsetof(OnlineRacer, field_122c));
}
}  // namespace nfs::frontend

static_assert(offsetof(nfs::frontend::OnlineRacer, field_fac) == 0xfac);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_1156) == 0x1156);
static_assert(sizeof(nfs::frontend::OnlineRacer::field_fac) == 0x198);
static_assert(sizeof(nfs::frontend::OnlineRacer::field_1156) == 16);

static_assert(offsetof(nfs::frontend::OnlineRacer, field_f68) == 0xf68);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_f6c) == 0xf6c);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_f98) == 0xf98);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_f9c) == 0xf9c);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_f9d) == 0xf9d);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_f9e) == 0xf9e);
static_assert(offsetof(nfs::frontend::OnlineRacer, field_f90) == 0xf90);

static_assert(offsetof(nfs::frontend::OnlineRacer, sessionMode) == 0x1144);
static_assert(offsetof(nfs::frontend::OnlineRacer, sessionTag) == 0x1150);
static_assert(offsetof(nfs::frontend::OnlineRacer, modeTag) == 0x1170);
static_assert(offsetof(nfs::frontend::OnlineRacer, modeTwoTimerA) == 0x1254);
static_assert(offsetof(nfs::frontend::OnlineRacer, modeTwoTimerB) == 0x1258);
static_assert(offsetof(nfs::frontend::OnlineRacer, modeTwoClockWord) == 0x1260);
static_assert(offsetof(nfs::frontend::OnlineRacer::ModeArguments, tag) == 4);
static_assert(sizeof(nfs::frontend::OnlineRacer::ModeArguments) == 8);

static_assert(offsetof(nfs::frontend::OnlineRacer, retainAfterRace) == 0x1155);
