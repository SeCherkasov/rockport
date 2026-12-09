#pragma once

#include <cstddef>

namespace nfs::video {

// Stream blocks are borrowed from the stream; the entries themselves own nothing.
struct StreamEntry {
    void* originalBlock;
    void* data;
    unsigned size;
};
static_assert(sizeof(StreamEntry) == 12);
static_assert(offsetof(StreamEntry, data) == 4);
static_assert(offsetof(StreamEntry, size) == 8);

// Allocated as 0x94 bytes by 0x00542A40. Unknown fields remain opaque.
struct AvPlayer {
    static AvPlayer* Construct(void* storage, void* source, void* owner, int first, int second);
    unsigned GetFirstFrame(void* owner, unsigned elapsedOffsetBits);
    bool IsTimeForDecode();
    bool IsAudioFinished();
    int SetLevel(unsigned level);
    int Unpause();
    unsigned SubmitEncoded(unsigned whenBits);
    int FetchStreamEntry(void* context, void** entry);
    void ReleaseStreamEntry(void** entry);
    static int FetchStreamCallback(void* context, void** holder, void** entry);
    static void ReleaseStreamCallback(void* context, void** holder, void** entry);
    void Destroy();
    void* soundReader;
    void* videoBuffer;
    void* audioBuffer;
    unsigned char pad_c[0x8];
    unsigned char ownsAudioStream;
    unsigned char pad_15[0x7];
    unsigned field_1c;
    int field_20;
    void* field_24;
    int field_28;
    void* field_2c;
    void* stream;
    void* audioStream;
    void* field_38;
    void* field_3c;
    unsigned elapsedOffset;
    unsigned decodeThreshold;
    float decodePosition;
    int field_4c;
    unsigned field_50;
    int field_54;
    unsigned field_58;
    void* clock;
    AvPlayer* callbackOwner;
    void* decoder;
    unsigned char pad_68[0xc];
    int field_74;
    StreamEntry entries[2];
    int entryIndex;
};

// The movie-player ABI is split across several embedded objects. These
// owners keep their operations together while the address adapters preserve
// the original thiscall entry points.
struct AvPlayerInterfaceSet {
    unsigned table;
    void* firstInterface;
    void* secondInterface;
    void* thirdInterface;
    unsigned fourthInterface;
    void* fifthInterface;
    int referenceCount;

    void RestorePureBaseTable();
    int AddReference();
    int Release();
    AvPlayerInterfaceSet* Construct(const void* interfaces);
    void Destroy();
    AvPlayerInterfaceSet* RestoreTable(unsigned tableAddress);
    AvPlayerInterfaceSet* Delete(unsigned flags);
};
static_assert(offsetof(AvPlayerInterfaceSet, firstInterface) == 0x4);
static_assert(offsetof(AvPlayerInterfaceSet, fourthInterface) == 0x10);
static_assert(offsetof(AvPlayerInterfaceSet, fifthInterface) == 0x14);
static_assert(offsetof(AvPlayerInterfaceSet, referenceCount) == 0x18);
static_assert(sizeof(AvPlayerInterfaceSet) == 0x1c);

struct GlobalAvPlayer : AvPlayerInterfaceSet {
    unsigned char embeddedPart[0x68];

    GlobalAvPlayer* Construct(void* interfaces);
    void Destroy();
    GlobalAvPlayer* Delete(unsigned flags);
    unsigned ResetPart();
};
static_assert(sizeof(GlobalAvPlayer) == 0x84);

struct AvPlayerClock {
    unsigned char pad_0[0x10];
    unsigned level;

    void SetLevel(unsigned value);
};
static_assert(offsetof(AvPlayerClock, level) == 0x10);

struct AvPlayerAttachedPart {
    unsigned char pad_0[0x18];
    void* attached;

    void Release();
};
static_assert(offsetof(AvPlayerAttachedPart, attached) == 0x18);

struct AvPlayerCodecPart {
    unsigned table;
    unsigned char pad_4[0x14];
    float elapsed;
    unsigned frameCount;
    unsigned char pad_20[0x4];
    void* firstRingHead;
    void* firstRingTail;
    void* secondRingHead;
    void* secondRingTail;
    unsigned unk_34;

    AvPlayerCodecPart* Construct();
    static void* Create();
    AvPlayerCodecPart* Delete(unsigned flags);
    static void* DeleteSecondary(void* self, unsigned flags);
    static void* DeleteTertiary(void* self, unsigned flags);
};
static_assert(offsetof(AvPlayerCodecPart, elapsed) == 0x18);
static_assert(offsetof(AvPlayerCodecPart, frameCount) == 0x1c);
static_assert(offsetof(AvPlayerCodecPart, firstRingHead) == 0x24);
static_assert(offsetof(AvPlayerCodecPart, secondRingHead) == 0x2c);
static_assert(sizeof(AvPlayerCodecPart) == 0x38);

struct AvPlayerMemberPart {
    unsigned table;
    AvPlayerMemberPart* Delete(unsigned flags);
};
static_assert(offsetof(AvPlayer, soundReader) == 0x0);
static_assert(offsetof(AvPlayer, videoBuffer) == 0x4);
static_assert(offsetof(AvPlayer, audioBuffer) == 0x8);
static_assert(offsetof(AvPlayer, ownsAudioStream) == 0x14);
static_assert(offsetof(AvPlayer, field_1c) == 0x1c);
static_assert(offsetof(AvPlayer, field_20) == 0x20);
static_assert(offsetof(AvPlayer, field_24) == 0x24);
static_assert(offsetof(AvPlayer, field_28) == 0x28);
static_assert(offsetof(AvPlayer, field_2c) == 0x2c);
static_assert(offsetof(AvPlayer, stream) == 0x30);
static_assert(offsetof(AvPlayer, audioStream) == 0x34);
static_assert(offsetof(AvPlayer, field_38) == 0x38);
static_assert(offsetof(AvPlayer, field_3c) == 0x3c);
static_assert(offsetof(AvPlayer, elapsedOffset) == 0x40);
static_assert(offsetof(AvPlayer, decodeThreshold) == 0x44);
static_assert(offsetof(AvPlayer, decodePosition) == 0x48);
static_assert(offsetof(AvPlayer, field_4c) == 0x4c);
static_assert(offsetof(AvPlayer, field_50) == 0x50);
static_assert(offsetof(AvPlayer, field_54) == 0x54);
static_assert(offsetof(AvPlayer, field_58) == 0x58);
static_assert(offsetof(AvPlayer, clock) == 0x5c);
static_assert(offsetof(AvPlayer, callbackOwner) == 0x60);
static_assert(offsetof(AvPlayer, decoder) == 0x64);
static_assert(offsetof(AvPlayer, field_74) == 0x74);
static_assert(offsetof(AvPlayer, entries) == 0x78);

static_assert(offsetof(AvPlayer, entryIndex) == 0x90);
static_assert(sizeof(AvPlayer) == 0x94);
}  // namespace nfs::video
