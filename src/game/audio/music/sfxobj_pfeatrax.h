#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
struct PursuitTrackKey;
struct SFXObj_PFEATrax;

// The three stream callbacks used by the pursuit state machine. The
// surrounding table remains shared with the legacy controller.
struct __attribute__((may_alias)) PursuitStreamDispatch {
    using StreamCallback = void NFS_THISCALL(void*, unsigned);
    using TargetCallback = unsigned NFS_THISCALL(SFXObj_PFEATrax*, int);

    unsigned unk_00[14];
    StreamCallback* switchStream;
    StreamCallback* queueStream;
    TargetCallback* selectTarget;
};
static_assert(offsetof(PursuitStreamDispatch, switchStream) == 0x38);
static_assert(offsetof(PursuitStreamDispatch, queueStream) == 0x3c);
static_assert(offsetof(PursuitStreamDispatch, selectTarget) == 0x40);

// SFXObj_PFEATrax, as its methods read it. Offsets are from the bodies at
// 0x004DF0B0, 0x004DF110, 0x004DF1C0, 0x004DF9F0, 0x004DFAA0, 0x004DFB80,
// 0x004DFBE0, 0x004E79A0, 0x004E7B50, 0x004E7BC0, 0x004F0660, 0x004F0770,
// 0x004F6C80, 0x004F6EA0, 0x004F8830; the size is not known (no constructor
// read).
// Fields at +0x128, +0x12C, +0x13C, +0x144 are from the bodies at
// 0x004DF490, 0x004DF6D0, 0x004DF7E0, 0x004E7500, 0x004E7570, 0x004E7770,
// 0x004F4FC0 (their `this` traced to this class in the original:
// constructor, table slot or caller).
struct SFXObj_PFEATrax {
    static void NFS_THISCALL BeginPursuit(SFXObj_PFEATrax*);
    static unsigned NFS_THISCALL ShutdownCurrentTrack(SFXObj_PFEATrax*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL AnnounceTrack(SFXObj_PFEATrax*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL SelectTarget(SFXObj_PFEATrax* owner, int wanted);
    void SelectMusicBank();
    const volatile PursuitStreamDispatch& StreamDispatch() const volatile {
        return *reinterpret_cast<const volatile PursuitStreamDispatch*>(field_0);
    }
    unsigned field_0;
    int field_4;
    unsigned char field_8;
    unsigned char pad_9[0x3];
    int field_c;
    unsigned char pad_10[0xc];
    unsigned short field_1c;
    unsigned char pad_1e[0x6];
    int field_24;
    int field_28;
    unsigned char field_2c;
    unsigned char field_2d;
    unsigned char pad_2e[0x2];
    unsigned field_30;
    unsigned char pad_34[0x4];
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned char pad_44[0x8];
    unsigned field_4c;
    int field_50;
    int field_54;
    unsigned field_58;
    int field_5c;
    unsigned char pad_60[0xb0];
    void* field_110;
    unsigned field_114;
    unsigned char field_118;
    unsigned char field_119;
    unsigned char field_11a;
    unsigned char pad_11b[0x1];
    int field_11c;
    int field_120;
    unsigned char pad_124[0x4];
    unsigned field_128;
    unsigned field_12c;
    int field_130;
    int field_134;
    signed char field_138;
    signed char field_139;
    unsigned char pad_13a[0x2];
    unsigned field_13c;
    int field_140;
    int field_144;
    int field_148;
    int field_14c;
    int field_150;
    int field_154;
    int field_158;
    int field_15c;
    int field_160;
    int field_164;
    int field_168;
    void* field_16c;
    void* field_170;
    void* field_174;
    void* field_178;
    void* field_17c;
    void* field_180;
    void* field_184;
    void* field_188;
private:
    void PublishPursuitIdentifier();
    void InitializePursuitDefinition();
    void FinalizePursuitStart();
    static unsigned long long ReadCurrentChannelMask(SFXObj_PFEATrax*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long ClearStoppedTrackAndHoldBuffer(SFXObj_PFEATrax*, unsigned reply)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned BuildTrackKey(const char*, PursuitTrackKey*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned SynchronizeTrackMode(SFXObj_PFEATrax*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(SFXObj_PFEATrax, field_0) == 0x0);
static_assert(offsetof(SFXObj_PFEATrax, field_4) == 0x4);
static_assert(offsetof(SFXObj_PFEATrax, field_8) == 0x8);
static_assert(offsetof(SFXObj_PFEATrax, field_c) == 0xc);
static_assert(offsetof(SFXObj_PFEATrax, field_1c) == 0x1c);
static_assert(offsetof(SFXObj_PFEATrax, field_24) == 0x24);
static_assert(offsetof(SFXObj_PFEATrax, field_28) == 0x28);
static_assert(offsetof(SFXObj_PFEATrax, field_2c) == 0x2c);
static_assert(offsetof(SFXObj_PFEATrax, field_2d) == 0x2d);
static_assert(offsetof(SFXObj_PFEATrax, field_30) == 0x30);
static_assert(offsetof(SFXObj_PFEATrax, field_38) == 0x38);
static_assert(offsetof(SFXObj_PFEATrax, field_3c) == 0x3c);
static_assert(offsetof(SFXObj_PFEATrax, field_40) == 0x40);
static_assert(offsetof(SFXObj_PFEATrax, field_4c) == 0x4c);
static_assert(offsetof(SFXObj_PFEATrax, field_50) == 0x50);
static_assert(offsetof(SFXObj_PFEATrax, field_54) == 0x54);
static_assert(offsetof(SFXObj_PFEATrax, field_58) == 0x58);
static_assert(offsetof(SFXObj_PFEATrax, field_5c) == 0x5c);
static_assert(offsetof(SFXObj_PFEATrax, field_110) == 0x110);
static_assert(offsetof(SFXObj_PFEATrax, field_114) == 0x114);
static_assert(offsetof(SFXObj_PFEATrax, field_118) == 0x118);
static_assert(offsetof(SFXObj_PFEATrax, field_119) == 0x119);
static_assert(offsetof(SFXObj_PFEATrax, field_11a) == 0x11a);
static_assert(offsetof(SFXObj_PFEATrax, field_11c) == 0x11c);
static_assert(offsetof(SFXObj_PFEATrax, field_120) == 0x120);
static_assert(offsetof(SFXObj_PFEATrax, field_128) == 0x128);
static_assert(offsetof(SFXObj_PFEATrax, field_12c) == 0x12c);
static_assert(offsetof(SFXObj_PFEATrax, field_130) == 0x130);
static_assert(offsetof(SFXObj_PFEATrax, field_134) == 0x134);
static_assert(offsetof(SFXObj_PFEATrax, field_138) == 0x138);
static_assert(offsetof(SFXObj_PFEATrax, field_139) == 0x139);
static_assert(offsetof(SFXObj_PFEATrax, field_13c) == 0x13c);
static_assert(offsetof(SFXObj_PFEATrax, field_140) == 0x140);
static_assert(offsetof(SFXObj_PFEATrax, field_144) == 0x144);
static_assert(offsetof(SFXObj_PFEATrax, field_148) == 0x148);
static_assert(offsetof(SFXObj_PFEATrax, field_14c) == 0x14c);
static_assert(offsetof(SFXObj_PFEATrax, field_150) == 0x150);
static_assert(offsetof(SFXObj_PFEATrax, field_154) == 0x154);
static_assert(offsetof(SFXObj_PFEATrax, field_158) == 0x158);
static_assert(offsetof(SFXObj_PFEATrax, field_15c) == 0x15c);
static_assert(offsetof(SFXObj_PFEATrax, field_160) == 0x160);
static_assert(offsetof(SFXObj_PFEATrax, field_164) == 0x164);
static_assert(offsetof(SFXObj_PFEATrax, field_168) == 0x168);
static_assert(offsetof(SFXObj_PFEATrax, field_16c) == 0x16c);
static_assert(offsetof(SFXObj_PFEATrax, field_170) == 0x170);
static_assert(offsetof(SFXObj_PFEATrax, field_174) == 0x174);
static_assert(offsetof(SFXObj_PFEATrax, field_178) == 0x178);
static_assert(offsetof(SFXObj_PFEATrax, field_17c) == 0x17c);
static_assert(offsetof(SFXObj_PFEATrax, field_180) == 0x180);
static_assert(offsetof(SFXObj_PFEATrax, field_184) == 0x184);
static_assert(offsetof(SFXObj_PFEATrax, field_188) == 0x188);

}  // namespace nfs::audio
