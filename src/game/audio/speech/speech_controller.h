#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct SoundStreamChannel;
struct SpeechUpdateFrame;

// Borrowed prefix read by 6FF8E0/70F330/70FF80, with vtable 8B24F0. This does not
// declare the controller's complete size or the layout of its reader member.
struct __attribute__((may_alias)) SpeechController {
    unsigned table;
    unsigned char unk_04[0xc];
    void* storage10;
    unsigned char unk_14[0xc];
    void* storage20;
    void* storage24;
    unsigned flags28;
    SoundStreamChannel* stream;
    unsigned char unk_30[0x14];
    unsigned playback44;
    unsigned char unk_48[0x10];
    unsigned char reader[0x1c];
    unsigned vectorTable;
    unsigned char unk_78[4];
    void* vectorFirst;
    void* vectorCurrent;
    void* vectorEnd;
    void* request88;
    unsigned elapsed8c;
    int level90;
    short sample94;
    unsigned short unk_96;
    void* owned98;
    unsigned char stitchSettings[0x18];

    static SpeechController* Construct(SpeechController*)
        __attribute__((noipa, force_align_arg_pointer));
    static SpeechController* NFS_THISCALL ConstructEntry(SpeechController*)
        __attribute__((noipa, force_align_arg_pointer));

    // Native void slot +8 transports the final HeapFree physical EAX.
    unsigned LoadBanks() __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL BankTableSlot14(SpeechController*, unsigned)
        __attribute__((noipa));
    static unsigned NFS_THISCALL LoadBanksEntry(SpeechController*)
        __attribute__((noipa, force_align_arg_pointer));

    // Preserve the physical EAX also carried through native Advance716E30.
    unsigned PlayStitch(unsigned urgent);
    static unsigned NFS_THISCALL PlayStitchEntry(SpeechController*, unsigned)
        __attribute__((naked, noipa));

    unsigned StartRequest(void* request);
    unsigned Advance();
    unsigned Prestep();
    int BankLevel(int kind);
    static unsigned NFS_THISCALL PrestepEntry(SpeechController*)
        __attribute__((naked, noipa));
    static int NFS_THISCALL BankLevelEntry(SpeechController*, int kind)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned Update();
    static unsigned NFS_THISCALL UpdateEntry(SpeechController*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL StartRequestEntry(SpeechController*, void*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL AdvanceEntry(SpeechController*)
        __attribute__((noipa, force_align_arg_pointer));

    void Destroy();
    SpeechController* Delete(unsigned flags);
    static void NFS_THISCALL DestroyEntry(SpeechController*)
        __attribute__((noipa, force_align_arg_pointer));
    static SpeechController* NFS_THISCALL DeleteEntry(SpeechController*, unsigned)
        __attribute__((naked, noipa));

private:
    static unsigned PrestepIncoming(SpeechController*, unsigned incomingReply)
        __attribute__((noipa, force_align_arg_pointer));
    void PublishEventLevel(SpeechUpdateFrame&);
    unsigned SpeakerCount() const;
    unsigned DiscardSpentSpeakers(SpeechUpdateFrame&);
    unsigned UpdatePendingRequest(SpeechUpdateFrame&, int observed);
    unsigned RetireEvent(void* event);
    static unsigned StartRequestIncoming(SpeechController*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned PlayStitchIncoming(SpeechController*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static SpeechController* DeleteIncoming(SpeechController*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(SpeechController, storage10) == 0x10);
static_assert(offsetof(SpeechController, storage20) == 0x20);
static_assert(offsetof(SpeechController, storage24) == 0x24);
static_assert(offsetof(SpeechController, flags28) == 0x28);
static_assert(offsetof(SpeechController, request88) == 0x88);
static_assert(offsetof(SpeechController, elapsed8c) == 0x8c);
static_assert(offsetof(SpeechController, level90) == 0x90);
static_assert(offsetof(SpeechController, sample94) == 0x94);
static_assert(offsetof(SpeechController, stream) == 0x2c);
static_assert(offsetof(SpeechController, playback44) == 0x44);
static_assert(offsetof(SpeechController, reader) == 0x58);
static_assert(offsetof(SpeechController, vectorTable) == 0x74);
static_assert(offsetof(SpeechController, vectorFirst) == 0x7c);
static_assert(offsetof(SpeechController, vectorCurrent) == 0x80);
static_assert(offsetof(SpeechController, vectorEnd) == 0x84);
static_assert(offsetof(SpeechController, owned98) == 0x98);
static_assert(offsetof(SpeechController, stitchSettings) == 0x9c);
}  // namespace nfs::audio
