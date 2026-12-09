#pragma once
#include <cstddef>

#include "game/math/calculation.h"
namespace nfs::anim {
struct AnimationChannelBank;
struct ControllerChannelEntries;
struct WorldControllerEntries;
struct WorldControllerStateEntries;
// Observed prefix only; no allocation extent is inferred from these methods.
struct __attribute__((may_alias)) CWorldAnimCtrl {
    union {
        unsigned char unknown00[8];
        unsigned char pad_0[8];
    };
    union {
        unsigned volatile directionState;
        unsigned volatile field_8;
    };
    union {
        unsigned volatile unknown0c;
        unsigned volatile field_c;
    };
    union {
        int volatile playbackState;
        unsigned volatile field_10;
    };
    union {
        float volatile firstBlendTime;
        unsigned volatile firstBlendTimeWord;
        unsigned volatile field_14;
    };
    union {
        float volatile secondBlendTime;
        unsigned volatile secondBlendTimeWord;
        unsigned volatile field_18;
    };
    union {
        unsigned char unknown1c[4];
        unsigned char pad_1c[4];
    };
    union {
        void* volatile poseSource;
        unsigned volatile field_20;
    };
    union {
        void* volatile samples;
        unsigned char pad_24[4];
    };
    union {
        unsigned volatile matrixCount;
        unsigned volatile field_28;
    };
    union {
        unsigned char* volatile matrices;
        unsigned char pad_2c[4];
    };
    union {
        unsigned volatile unknown30;
        unsigned volatile field_30;
    };
    union {
        unsigned volatile flags;
        unsigned volatile field_34;
    };
    union {
        int volatile firstFrame;
        unsigned volatile firstFrameWord;
        unsigned volatile field_38;
    };
    union {
        int volatile lastFrame;
        unsigned volatile lastFrameWord;
        unsigned volatile field_3c;
    };
    union {
        float volatile frameRate;
        unsigned volatile frameRateWord;
        unsigned char pad_40[4];
    };
    union {
        void* volatile channels[4];
        struct {
            unsigned volatile field_44, field_48, field_4c, field_50;
        };
    };
    union {
        unsigned volatile unknown54;
        unsigned volatile field_54;
    };
    union {
        unsigned volatile unknown58;
        unsigned volatile field_58;
    };
    union {
        float volatile speed;
        unsigned volatile speedWord;
        unsigned char pad_5c[4];
    };
    union {
        float volatile length;
        unsigned volatile lengthWord;
        unsigned volatile field_60;
    };
    union {
        float volatile cursor;
        unsigned volatile cursorWord;
        unsigned volatile field_64;
    };
    union {
        float volatile firstBlendSpan;
        unsigned volatile firstBlendSpanWord;
        unsigned volatile field_68;
    };
    union {
        float volatile secondBlendSpan;
        unsigned volatile secondBlendSpanWord;
        unsigned volatile field_6c;
    };
    union {
        unsigned volatile channelReady;
        unsigned volatile field_70;
    };

    CWorldAnimCtrl* Initialize();
    void Destroy();
    void Cleanup();
    void Purge();
    void Seek(float time);
    void SeekWord(unsigned timeWord);
    int AcquireChannel(unsigned hash, unsigned index);
    int AcquireNamedChannel(void* name, unsigned slot);
    int AcquireBankChannel(AnimationChannelBank& bank, unsigned index, unsigned slot);
    int Advance(float elapsed);
    int AdvanceWord(unsigned elapsedWord);
    void BuildPose();
    int UpdatePose();
    void PoseAt(unsigned timeWord, void* matrix);
    void ReleaseStorage();
    void Reset();
    void SetLoopRange(int first, int second);
    math::Calculation GetLoopStartTime() const;
    math::Calculation GetLoopEndTime() const;
    void Step();
    void HoldAtEnd();
    void HoldAtStart();
    bool IsFirstBlendReady() const;
    bool IsSecondBlendReady() const;
    math::Calculation GetFrameCursor() const;
    void SetFrameCursor(float frames);
    math::Calculation GetFrameLength() const;

   private:
    friend struct ControllerChannelEntries;
    int AttachChannel(void* channel, unsigned slot, volatile unsigned* savedEdi = nullptr,
                      unsigned* restoredEdi = nullptr);
    unsigned long long AcquireNamedChannelArguments(volatile unsigned* words,
                                                    unsigned savedEsi, unsigned savedEdi);
    unsigned long long AcquireBankChannelArguments(volatile unsigned* words,
                                                   unsigned savedEsi, unsigned savedEdi);
    void ResetPlayback();
    void ReleaseStorage(void* capturedSamples);
    math::Calculation FramePosition(int frame);
    void SeekArgument(volatile unsigned& word);
    int AcquireChannelArguments(const volatile unsigned* words);
    int AdvanceArgument(volatile unsigned& word);
    void PoseAtArguments(const volatile unsigned* words);
    void BuildCapturedPose();
    unsigned SetLoopRangeArguments(const volatile unsigned* words,
                                   unsigned& capturedSecond);
    unsigned short StepStatus();
    unsigned HoldAtEndResult();
    unsigned FirstBlendResult() const;
    unsigned SecondBlendResult() const;
    void SetFrameCursorArgument(const volatile float& frames);
    friend struct WorldControllerEntries;
    friend struct WorldControllerStateEntries;
};
#if defined(__i386__)
static_assert(sizeof(CWorldAnimCtrl) == 0x74);
static_assert(offsetof(CWorldAnimCtrl, poseSource) == 0x20);
static_assert(offsetof(CWorldAnimCtrl, samples) == 0x24);
static_assert(offsetof(CWorldAnimCtrl, matrices) == 0x2c);
static_assert(offsetof(CWorldAnimCtrl, flags) == 0x34);
static_assert(offsetof(CWorldAnimCtrl, frameRate) == 0x40);
static_assert(offsetof(CWorldAnimCtrl, channels) == 0x44);
static_assert(offsetof(CWorldAnimCtrl, speed) == 0x5c);
static_assert(offsetof(CWorldAnimCtrl, cursor) == 0x64);
static_assert(offsetof(CWorldAnimCtrl, field_8) == 0x8);
static_assert(offsetof(CWorldAnimCtrl, field_c) == 0xc);
static_assert(offsetof(CWorldAnimCtrl, field_10) == 0x10);
static_assert(offsetof(CWorldAnimCtrl, field_14) == 0x14);
static_assert(offsetof(CWorldAnimCtrl, field_18) == 0x18);
static_assert(offsetof(CWorldAnimCtrl, field_20) == 0x20);
static_assert(offsetof(CWorldAnimCtrl, field_28) == 0x28);
static_assert(offsetof(CWorldAnimCtrl, field_30) == 0x30);
static_assert(offsetof(CWorldAnimCtrl, field_34) == 0x34);
static_assert(offsetof(CWorldAnimCtrl, field_38) == 0x38);
static_assert(offsetof(CWorldAnimCtrl, field_3c) == 0x3c);
static_assert(offsetof(CWorldAnimCtrl, field_44) == 0x44);
static_assert(offsetof(CWorldAnimCtrl, field_48) == 0x48);
static_assert(offsetof(CWorldAnimCtrl, field_4c) == 0x4c);
static_assert(offsetof(CWorldAnimCtrl, field_50) == 0x50);
static_assert(offsetof(CWorldAnimCtrl, field_54) == 0x54);
static_assert(offsetof(CWorldAnimCtrl, field_58) == 0x58);
static_assert(offsetof(CWorldAnimCtrl, field_60) == 0x60);
static_assert(offsetof(CWorldAnimCtrl, field_64) == 0x64);
static_assert(offsetof(CWorldAnimCtrl, field_68) == 0x68);
static_assert(offsetof(CWorldAnimCtrl, field_6c) == 0x6c);
static_assert(offsetof(CWorldAnimCtrl, field_70) == 0x70);

#endif
}  // namespace nfs::anim
