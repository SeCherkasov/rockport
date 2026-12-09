#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// Only the queue prefix/stride used by SoundAI's record selection is known.
struct SpeechRecordQueue {
    unsigned unk_00;
    unsigned begin;
    unsigned end;
    unsigned unk_0c;
};
static_assert(offsetof(SpeechRecordQueue, begin) == 4);
static_assert(offsetof(SpeechRecordQueue, end) == 8);
static_assert(sizeof(SpeechRecordQueue) == 0x10);

// SoundAI, as its methods read it. Offsets are from the bodies at 0x00701070,
// 0x00701510, 0x00715820, 0x0071C930, 0x0071CB10, 0x0071CC80, 0x0071D080,
// 0x00720850, 0x00720DC0, 0x00721560 (on the task base at +0x08) and
// 0x00704D50 (on the listener base at +0x38); the size is not known (no
// allocation site read).
// The fields +0x5C, +0x60, +0x6C, +0x158, +0x1A4, +0x1A8 are read by the
// bodies at 0x00701170, 0x00704E70, 0x0070DB50, 0x00713310 (this-flow
// attribution).
struct SoundAI {
    // Lookup in the eight-byte pursuer rows of the explicit SoundAI context.
    static void* FindClosestCop(void*, unsigned char require_class, unsigned char accept_flagged)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FindCopById(void*, unsigned id)
        __attribute__((noipa, force_align_arg_pointer));
    static void* NFS_THISCALL FindClosestCopNative(void*, unsigned char, unsigned char)
        __attribute__((naked, noipa));
    static void* NFS_THISCALL FindCopByIdNative(void*, unsigned)
        __attribute__((naked, noipa));
    static void NFS_THISCALL SynchronizePursuit(void* self);
    static void NFS_THISCALL SynchronizePursuitSpeech(void* self, int mode);
    static void NFS_THISCALL EnlistPursuitVehicle(SoundAI* self, void* vehicle);
    static void NFS_THISCALL SynchronizeFormations(SoundAI* self);
    static void NFS_THISCALL SynchronizePlayers(SoundAI* self);
    static void NFS_THISCALL ShuffleActors(SoundAI* self);
    static void NFS_THISCALL SynchronizeActors(SoundAI* self);
    static unsigned NFS_THISCALL TakeSpeechRecord(SoundAI* self, int kind)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned RefillSpeechRecordQueue(SpeechRecordQueue* queue,
                                            int first, int last,
                                             unsigned incomingReply = 0u)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL TakeSpeechRecordEntry(SoundAI*, int)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL RefillSpeechRecordQueueEntry(
        SoundAI*, SpeechRecordQueue*, int, int)
        __attribute__((naked, noipa));
    unsigned PursuerCount() const;
    int VoiceWordCount() const;
    unsigned MusicStateReply();
    void* FindRoadblockFallback();
    void ReleaseGlobalVoices();
    unsigned char RunSoundTask(volatile unsigned* incoming);
private:
    static unsigned FillSpeechRecordQueue(unsigned queue, unsigned power,
                                          unsigned last, volatile unsigned* source,
                                          unsigned reply)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ShuffleSpeechRecordQueue(unsigned queue, unsigned reply)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FindClosestCopArguments(void*, volatile void*, volatile float*)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FindCopByIdArguments(void*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void PrepareActorCollection(unsigned char* vector);
    void UpdateNearestActorState(unsigned char* vector);
    void SynchronizeActorVoices(unsigned char* vector);
    void** EnlistCollectedActors(unsigned char* vector);
    void RemoveFirstStaleActorVoice();
    void FinalizeActorCollection(unsigned char* vector, void** first);
    void RememberActorVoice(void* voice);
    void CollectPursuitLists(unsigned* active, unsigned* idle);
    void RemoveIdlePursuitDuplicates(unsigned* active, unsigned* idle, void** last);
    void CullActivePursuitDuplicates(unsigned* active, void** first, void**& last);
    void SelectPursuitSpeaker(unsigned* active, void** last);
    static void ReleasePursuitLists(unsigned* active, unsigned* idle);
    void CountActivePursuitVehicles(void* vehicle);
    void SynchronizePlayerCustomization(void* player, void* vehicle);
    void SynchronizePlayerMotion(void* player, void* vehicle);
    void AnnounceHeatStep(void* heat, int step);
    void SynchronizePlayerHeat(void* heat);
    void SynchronizePursuitMusic();
    void SynchronizePursuitLevels(void* heat);
    void SmoothPlayerHeading(void* player);
    void IncludeFormationMember(void* member);
    void ExcludeFormationMember(void* member);
    void PublishFormationStatus();
    struct PursuitEnlistment;
    bool PreparePursuitEnlistment(PursuitEnlistment& enlistment);
    void SelectReusablePursuer(PursuitEnlistment& enlistment);
    bool AcquirePursuitVoice(PursuitEnlistment& enlistment);
    void ActivatePursuitVoice(PursuitEnlistment& enlistment);
    bool SuppressesDeadAir();
    int ElapsedDeadAirTicks();
    void SynchronizeSoundActors();
    void SynchronizeSoundRequests();
public:
    unsigned char pad_0[0x4c];
    int field_4c;
    int field_50;
    unsigned char field_54;
    unsigned char pad_55[0x7];
    unsigned char* field_5c;
    unsigned char* field_60;
    unsigned char* voicePairCapacity;
    unsigned char pad_68[4];
    int* field_6c;
    unsigned char pad_70[8];
    SpeechRecordQueue speechRecordQueues[6];
    void* field_d8;
    void* field_dc;
    void* field_e0;
    unsigned char pad_e4[8];
    unsigned* voiceWordsBegin;
    unsigned* voiceWordsEnd;
    unsigned* voiceWordsCapacity;
    float field_f8;
    unsigned char pad_fc[0x4];
    unsigned field_100;
    int field_104;
    float field_108;
    float field_10c;
    float field_110;
    float field_114;
    float field_118;
    float field_11c;
    float field_120;
    float field_124;
    float field_128;
    float field_12c;
    void* field_130;
    void* field_134;
    int field_138;
    unsigned field_13c;
    float field_140;
    unsigned char pad_144[0x4];
    short field_148;
    unsigned char pad_14a[0x2];
    int field_14c;
    int field_150;
    unsigned field_154;
    unsigned field_158;
    unsigned char pad_15c[0x1];
    unsigned char field_15d;
    unsigned char pad_15e[0x6];
    float field_164;
    unsigned char pad_168[0x1c];
    void* field_184;
    unsigned char pad_188[0x8];
    unsigned char field_190;
    unsigned char pad_191[0x13];
    unsigned field_1a4;
    int field_1a8;
    unsigned char pad_1ac[0x28];
    int field_1d4;
    int field_1d8;
    float field_1dc;
    unsigned char pad_1e0[0x4];
    int field_1e4;
    unsigned field_1e8;
    unsigned char pad_1ec[0x4];
    unsigned field_1f0;
    unsigned char pad_1f4[0x4];
    unsigned char field_1f8;
    unsigned char pad_1f9[0x3];
    void* field_1fc;
    void* field_200;
    void* field_204;
    void* field_208;
    void* field_20c;
    unsigned field_210;
    unsigned field_214;
    unsigned field_218;
    unsigned field_21c;
    unsigned field_220;
    unsigned field_224;
    unsigned field_228;
    unsigned field_22c;
};
static_assert(offsetof(SoundAI, field_4c) == 0x4c);
static_assert(offsetof(SoundAI, field_50) == 0x50);
static_assert(offsetof(SoundAI, field_54) == 0x54);
static_assert(offsetof(SoundAI, field_5c) == 0x5c);
static_assert(offsetof(SoundAI, field_60) == 0x60);
static_assert(offsetof(SoundAI, voicePairCapacity) == 0x64);
static_assert(offsetof(SoundAI, voiceWordsBegin) == 0xec);
static_assert(offsetof(SoundAI, voiceWordsEnd) == 0xf0);
static_assert(offsetof(SoundAI, voiceWordsCapacity) == 0xf4);
static_assert(offsetof(SoundAI, field_6c) == 0x6c);
static_assert(offsetof(SoundAI, speechRecordQueues) == 0x78);
static_assert(offsetof(SoundAI, speechRecordQueues) + 5 * sizeof(SpeechRecordQueue) == 0xc8);
static_assert(offsetof(SoundAI, field_d8) == 0xd8);
static_assert(offsetof(SoundAI, field_dc) == 0xdc);
static_assert(offsetof(SoundAI, field_e0) == 0xe0);
static_assert(offsetof(SoundAI, field_f8) == 0xf8);
static_assert(offsetof(SoundAI, field_100) == 0x100);
static_assert(offsetof(SoundAI, field_104) == 0x104);
static_assert(offsetof(SoundAI, field_108) == 0x108);
static_assert(offsetof(SoundAI, field_10c) == 0x10c);
static_assert(offsetof(SoundAI, field_110) == 0x110);
static_assert(offsetof(SoundAI, field_114) == 0x114);
static_assert(offsetof(SoundAI, field_118) == 0x118);
static_assert(offsetof(SoundAI, field_11c) == 0x11c);
static_assert(offsetof(SoundAI, field_120) == 0x120);
static_assert(offsetof(SoundAI, field_124) == 0x124);
static_assert(offsetof(SoundAI, field_128) == 0x128);
static_assert(offsetof(SoundAI, field_12c) == 0x12c);
static_assert(offsetof(SoundAI, field_130) == 0x130);
static_assert(offsetof(SoundAI, field_134) == 0x134);
static_assert(offsetof(SoundAI, field_138) == 0x138);
static_assert(offsetof(SoundAI, field_13c) == 0x13c);
static_assert(offsetof(SoundAI, field_140) == 0x140);
static_assert(offsetof(SoundAI, field_148) == 0x148);
static_assert(offsetof(SoundAI, field_14c) == 0x14c);
static_assert(offsetof(SoundAI, field_150) == 0x150);
static_assert(offsetof(SoundAI, field_154) == 0x154);
static_assert(offsetof(SoundAI, field_158) == 0x158);
static_assert(offsetof(SoundAI, field_15d) == 0x15d);
static_assert(offsetof(SoundAI, field_164) == 0x164);
static_assert(offsetof(SoundAI, field_184) == 0x184);
static_assert(offsetof(SoundAI, field_190) == 0x190);
static_assert(offsetof(SoundAI, field_1a4) == 0x1a4);
static_assert(offsetof(SoundAI, field_1a8) == 0x1a8);
static_assert(offsetof(SoundAI, field_1d4) == 0x1d4);
static_assert(offsetof(SoundAI, field_1d8) == 0x1d8);
static_assert(offsetof(SoundAI, field_1dc) == 0x1dc);
static_assert(offsetof(SoundAI, field_1e4) == 0x1e4);
static_assert(offsetof(SoundAI, field_1e8) == 0x1e8);
static_assert(offsetof(SoundAI, field_1f0) == 0x1f0);
static_assert(offsetof(SoundAI, field_1f8) == 0x1f8);
static_assert(offsetof(SoundAI, field_1fc) == 0x1fc);
static_assert(offsetof(SoundAI, field_200) == 0x200);
static_assert(offsetof(SoundAI, field_204) == 0x204);
static_assert(offsetof(SoundAI, field_208) == 0x208);
static_assert(offsetof(SoundAI, field_20c) == 0x20c);
static_assert(offsetof(SoundAI, field_210) == 0x210);
static_assert(offsetof(SoundAI, field_214) == 0x214);
static_assert(offsetof(SoundAI, field_218) == 0x218);
static_assert(offsetof(SoundAI, field_21c) == 0x21c);
static_assert(offsetof(SoundAI, field_220) == 0x220);
static_assert(offsetof(SoundAI, field_224) == 0x224);
static_assert(offsetof(SoundAI, field_228) == 0x228);
static_assert(offsetof(SoundAI, field_22c) == 0x22c);


}  // namespace nfs::audio
