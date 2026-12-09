#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend { struct OnlineRacer; }

namespace nfs::net {

struct BitStreamRecord;

// OnlineManager, as its methods read it. Offsets are from the bodies at
// 0x00736000, 0x007412D0, 0x00755140; the size is not known (no constructor
// read). Proven participant/transfer/clock fields have domain names; legacy
// aliases remain for unrelated retained consumers. Unknown fields keep their offsets.
// The fields at +0x8, +0xC, +0x10, +0x14, +0x18, +0x19, +0x1A, +0x2C, +0x40,
// +0x44, +0x48, +0x4C, +0x50, +0x54, +0x58, +0x5C, +0x60, +0x64, +0x68,
// +0x78, +0xC0, +0xC4, +0x111, +0x112, +0x114 are from the bodies at
// 0x00735620, 0x007358B0, 0x00735960, 0x007359F0, 0x00735A30, 0x00735C10,
// 0x00735FD0, 0x00736100, 0x00741360, 0x007415D0, 0x00741780, 0x007552A0,
// 0x00761240, 0x007612C0, 0x00761700, 0x007617D0.
// Additional fixed accesses: 0x007357F0, 0x00735960, 0x00741BF0,
// 0x00761B30. This prefix ends at +0x11A; it bounds no indexed table,
// string or pointee reached through it. Tick words wrap modulo 2^32.
struct OnlineManager {
    static int InitializeAtStartup();

    static unsigned char NFS_THISCALL ReadEntriesFlag(const OnlineManager*);
    static unsigned char NFS_THISCALL ReadKindFiveFlag(const OnlineManager*);

    union { int field_0; int sessionKind; };
    union { void* field_4; void* preferredParticipant; };
    union {
        struct { void* field_8; void* field_c; void* field_10; void* field_14; };
        void* participants[4];
    };
    unsigned char field_18;
    union { unsigned char field_19; unsigned char pendingWork; };
    unsigned char field_1a;
    unsigned char pad_1b[1];
    unsigned field_1c;
    union { unsigned field_20; unsigned clockEpoch; };
    unsigned char pad_24[4];
    union { unsigned field_28; unsigned clockOffset; };
    union { unsigned char field_2c; unsigned char clockRunning; };
    unsigned char pad_2d[0x3];
    union { unsigned field_30; unsigned countdownStamp; };
    union { float field_34; float countdownSeconds; };
    float field_38;
    unsigned char pad_3c[0x4];
    union { float field_40; float clockLimit; };
    union { unsigned field_44; unsigned clockTag; };
    unsigned field_48;
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    unsigned field_58;
    unsigned field_5c;
    unsigned field_60;
    unsigned field_64;
    unsigned char field_68;
    unsigned char pad_69[3];
    unsigned field_6c;
    unsigned field_70;
    unsigned field_74;
    union { unsigned field_78; unsigned readyStamp; };
    unsigned field_7c;
    // 0x00735FD0 copies 16 words; 0x00736000 reads four 16-byte
    // name windows and clears all 16 words. This gives no string bound.
    union {
        unsigned field_80;
        unsigned name_words[16];
        char name_windows[4][16];
    };
    unsigned field_c0;
    unsigned field_c4;
    unsigned field_c8;
    unsigned field_cc;
    // 741CA0 compares the preferred participant state with this raw word.
    unsigned field_d0;
    unsigned char pad_d4[0x31];
    union { unsigned char field_105; unsigned char transferThresholdReached; };
    unsigned char pad_106[0x2];
    int field_108;
    float field_10c;
    unsigned char field_110;
    union { unsigned char field_111; unsigned char hasEntries; };
    unsigned char field_112;
    unsigned char pad_113[0x1];
    int field_114;
    union { unsigned char field_118; unsigned char kindFiveMarked; };
    unsigned char field_119;

    // Publish the preferred participant state and count a witnessed change.
    void SendPlayerState() __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL SendPlayerStateEntry(OnlineManager*)
        __attribute__((naked, noipa));

    // Receive both packet fields before applying the inherited four-slot bound.
    void ReceivePlayerState(BitStreamRecord*)
        __attribute__((noipa, force_align_arg_pointer));
    // Void domain API; this native entry also carries the legacy physical EAX.
    static void NFS_THISCALL ReceivePlayerStateEntry(OnlineManager*, BitStreamRecord*)
        __attribute__((naked, noipa));

    // Complete a race, publish its report, then retain or release the four cars.
    // Ordinary callers discard native incidental EAX; only the car release has
    // a meaningful full-word zero result.
    void CompleteRace(unsigned char full);
    unsigned ReleaseIdleCars();
    static void NFS_THISCALL CompleteRaceEntry(OnlineManager*, unsigned)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ReleaseIdleCarsEntry(OnlineManager*)
        __attribute__((naked, noipa));

    // Stop the session and retire finished participants in native callback order.
    static void NFS_THISCALL StopSession(void* self, unsigned char keep);
    static void NFS_THISCALL PruneFinishedParticipants(void* self);

    // Participant registry, transfer state, and synchronized race clock.
    void* ParticipantAt(unsigned index);
    frontend::OnlineRacer* ActivateParticipant(unsigned index) __attribute__((noipa));
    static frontend::OnlineRacer* NFS_THISCALL ActivateParticipantEntry(OnlineManager*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    void* FindParticipant(const char* name);
    void* FirstFlaggedParticipant();
    unsigned ParticipantCount();
    void PromoteParticipant(unsigned index);
    void MapParticipantNames();
    OnlineManager* LoadParticipantNames(const void* source);
    bool ReadyForTransfer();
    unsigned HasPendingWork();
    unsigned ReadyToLeave();
    void MarkKindFive();
    unsigned SetHasEntries(unsigned char ask);
    long double TrackTransfer(const volatile float& value);
    void ResetTransferState();
    unsigned Elapsed();
    void SetClockOffset(const volatile unsigned& stamp);
    unsigned ClockNow();
    struct __attribute__((may_alias)) ClockStartArguments {
        volatile unsigned first;
        volatile unsigned leadBits;
        volatile unsigned limitBits;
        volatile unsigned tag;
    };
    void StartClock(const ClockStartArguments& arguments);
    long double Remaining(unsigned now);
    long double HourPhase();

private:
    static unsigned ReceivePlayerStateBorrowed(OnlineManager*, BitStreamRecord*,
        volatile unsigned* index, volatile unsigned* value)
        __attribute__((noipa, force_align_arg_pointer));
    static void SendPlayerStateBorrowed(OnlineManager*, BitStreamRecord*)
        __attribute__((noipa, force_align_arg_pointer));
    struct CompletionFrame;
    static void PrepareCompletionMessage(OnlineManager*, CompletionFrame*)
        __attribute__((noipa, force_align_arg_pointer));
    static void CompleteRaceBorrowed(OnlineManager*, CompletionFrame*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ReleaseIdleCarsBorrowed(OnlineManager*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    void SettleParticipantModes();
    void MarkParticipantRetention();
    void ResolvePhotoFinish();
    void PublishCompletionReport();
    void StampRaceCompletion(volatile unsigned* argument);
};
static_assert(offsetof(OnlineManager, field_0) == 0x0);
static_assert(offsetof(OnlineManager, field_4) == 0x4);
static_assert(offsetof(OnlineManager, field_8) == 0x8);
static_assert(offsetof(OnlineManager, field_c) == 0xc);
static_assert(offsetof(OnlineManager, field_10) == 0x10);
static_assert(offsetof(OnlineManager, field_14) == 0x14);
static_assert(offsetof(OnlineManager, field_18) == 0x18);
static_assert(offsetof(OnlineManager, field_19) == 0x19);
static_assert(offsetof(OnlineManager, field_1a) == 0x1a);
static_assert(offsetof(OnlineManager, field_2c) == 0x2c);
static_assert(offsetof(OnlineManager, field_30) == 0x30);
static_assert(offsetof(OnlineManager, field_38) == 0x38);
static_assert(offsetof(OnlineManager, field_40) == 0x40);
static_assert(offsetof(OnlineManager, field_44) == 0x44);
static_assert(offsetof(OnlineManager, field_48) == 0x48);
static_assert(offsetof(OnlineManager, field_4c) == 0x4c);
static_assert(offsetof(OnlineManager, field_50) == 0x50);
static_assert(offsetof(OnlineManager, field_54) == 0x54);
static_assert(offsetof(OnlineManager, field_58) == 0x58);
static_assert(offsetof(OnlineManager, field_5c) == 0x5c);
static_assert(offsetof(OnlineManager, field_60) == 0x60);
static_assert(offsetof(OnlineManager, field_64) == 0x64);
static_assert(offsetof(OnlineManager, field_68) == 0x68);
static_assert(offsetof(OnlineManager, field_78) == 0x78);
static_assert(offsetof(OnlineManager, field_80) == 0x80);
static_assert(offsetof(OnlineManager, name_words) == 0x80);
static_assert(offsetof(OnlineManager, name_windows) == 0x80);
static_assert(sizeof(OnlineManager::name_words) == 0x40);
static_assert(sizeof(OnlineManager::name_windows) == 0x40);
static_assert(offsetof(OnlineManager, field_c0) == 0xc0);
static_assert(offsetof(OnlineManager, field_c4) == 0xc4);
static_assert(offsetof(OnlineManager, field_105) == 0x105);
static_assert(offsetof(OnlineManager, field_108) == 0x108);
static_assert(offsetof(OnlineManager, field_10c) == 0x10c);
static_assert(offsetof(OnlineManager, field_111) == 0x111);
static_assert(offsetof(OnlineManager, field_112) == 0x112);
static_assert(offsetof(OnlineManager, field_114) == 0x114);

static_assert(offsetof(OnlineManager, field_1c) == 0x1c);

static_assert(offsetof(OnlineManager, field_20) == 0x20);

static_assert(offsetof(OnlineManager, field_28) == 0x28);

static_assert(offsetof(OnlineManager, field_34) == 0x34);

static_assert(offsetof(OnlineManager, field_6c) == 0x6c);

static_assert(offsetof(OnlineManager, field_70) == 0x70);

static_assert(offsetof(OnlineManager, field_74) == 0x74);

static_assert(offsetof(OnlineManager, field_7c) == 0x7c);

static_assert(offsetof(OnlineManager, field_c8) == 0xc8);

static_assert(offsetof(OnlineManager, field_cc) == 0xcc);

static_assert(offsetof(OnlineManager, field_110) == 0x110);

static_assert(offsetof(OnlineManager, field_118) == 0x118);

static_assert(offsetof(OnlineManager, field_119) == 0x119);

static_assert(sizeof(OnlineManager::ClockStartArguments) == 16);
static_assert(offsetof(OnlineManager::ClockStartArguments, leadBits) == 4);
static_assert(offsetof(OnlineManager::ClockStartArguments, limitBits) == 8);
static_assert(offsetof(OnlineManager::ClockStartArguments, tag) == 12);

}  // namespace nfs::net

static_assert(offsetof(nfs::net::OnlineManager, participants) == 8);
static_assert(sizeof(nfs::net::OnlineManager::participants) == 16);
static_assert(offsetof(nfs::net::OnlineManager, clockEpoch) == 0x20);
static_assert(offsetof(nfs::net::OnlineManager, clockOffset) == 0x28);
static_assert(offsetof(nfs::net::OnlineManager, clockRunning) == 0x2c);
static_assert(offsetof(nfs::net::OnlineManager, countdownStamp) == 0x30);
static_assert(offsetof(nfs::net::OnlineManager, countdownSeconds) == 0x34);
static_assert(offsetof(nfs::net::OnlineManager, clockLimit) == 0x40);
static_assert(offsetof(nfs::net::OnlineManager, clockTag) == 0x44);

static_assert(offsetof(nfs::net::OnlineManager, field_d0) == 0xd0);
