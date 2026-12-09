#pragma once
#include <cstddef>

#include "game/math/calculation.h"
namespace nfs::anim {
struct AnimationChannelBank;
struct ControllerPoseEnvironment;
struct ControllerChannelEntries;
struct ControllerEntries;
struct ControllerStateEntries;
// Observed controller prefix. The first two words and unknown words retain their raw
// names.
struct __attribute__((may_alias)) CAnimCtrl {
    unsigned char unknown00[8];
    unsigned volatile directionState;
    union {
        unsigned volatile unknown0c;
        unsigned volatile field_c;
    };
    union {
        unsigned volatile unknown10;
        unsigned volatile field_10;
    };
    union {
        float volatile firstBlendTime;
        unsigned volatile firstBlendTimeWord;
    };
    union {
        float volatile secondBlendTime;
        unsigned volatile secondBlendTimeWord;
    };
    unsigned volatile key;
    void* volatile poseSource;
    union {
        void* volatile samples;
        unsigned volatile field_24;
    };
    union {
        unsigned volatile matrixCount;
        unsigned volatile field_28;
    };
    unsigned char* volatile matrices;
    union {
        unsigned volatile unknown30;
        unsigned volatile field_30;
    };
    unsigned volatile flags;
    union {
        unsigned volatile unknown38;
        int volatile loopStartFrame;
    };
    union {
        unsigned volatile unknown3c;
        int volatile loopEndFrame;
    };
    union {
        float volatile rangeStart;
        unsigned volatile rangeStartWord;
    };
    union {
        float volatile rangeEnd;
        unsigned volatile rangeEndWord;
    };
    union {
        void* volatile channels[4];
        struct {
            unsigned volatile unknown48, unknown4c, unknown50, field_54;
        };
    };
    union {
        unsigned volatile unknown58;
        unsigned volatile field_58;
    };
    union {
        unsigned volatile unknown5c;
        unsigned volatile field_5c;
    };
    union {
        float volatile speed;
        unsigned volatile speedWord;
    };
    union {
        float volatile length;
        unsigned volatile lengthWord;
    };
    union {
        float volatile cursor;
        unsigned volatile cursorWord;
    };
    union {
        float volatile firstBlendSpan;
        unsigned volatile firstBlendSpanWord;
    };
    union {
        float volatile secondBlendSpan;
        unsigned volatile secondBlendSpanWord;
    };
    union {
        unsigned volatile lastPoseTime;
        unsigned volatile field_74;
    };
    union {
        unsigned volatile frameStamp;
        unsigned volatile field_78;
    };
    union {
        unsigned volatile channelReady;
        unsigned volatile field_7c;
    };
#if defined(__x86_64__)
    const volatile float* manualStep = nullptr;
    const ControllerPoseEnvironment* poseEnvironment = nullptr;
#endif
    CAnimCtrl* Initialize();
    void Destroy();
    void Cleanup();
    void Purge();
    int AcquireChannel(unsigned hash, unsigned index);
    int AcquireNamedChannel(void* name, unsigned slot);
    int AcquireBankChannel(AnimationChannelBank& bank, unsigned index, unsigned slot);
    int Advance(float elapsed);
    int AdvanceWord(unsigned elapsedWord);
    int UpdatePose(unsigned char force);
    void PoseAt(unsigned timeWord, void* matrix);
    void ReleaseStorage();
    void Reset();
    void SetLoopRange(int first, int second);
    void Step();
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
    int AcquireChannelArguments(const volatile unsigned* words);
    int AdvanceArgument(volatile unsigned& word);
    void PoseAtArguments(const volatile unsigned* words);
    unsigned SetLoopRangeArguments(const volatile unsigned* words,
                                   unsigned& capturedSecond);
    unsigned short StepStatus();
    void SetFrameCursorArgument(const volatile float& frames);
    friend struct ControllerEntries;
    friend struct ControllerStateEntries;
};
#if defined(__i386__)
static_assert(sizeof(CAnimCtrl) == 0x80);
static_assert(offsetof(CAnimCtrl, poseSource) == 0x20);
static_assert(offsetof(CAnimCtrl, samples) == 0x24);
static_assert(offsetof(CAnimCtrl, matrices) == 0x2c);
static_assert(offsetof(CAnimCtrl, flags) == 0x34);
static_assert(offsetof(CAnimCtrl, channels) == 0x48);
static_assert(offsetof(CAnimCtrl, speed) == 0x60);
static_assert(offsetof(CAnimCtrl, cursor) == 0x68);
static_assert(offsetof(CAnimCtrl, channelReady) == 0x7c);
static_assert(offsetof(CAnimCtrl, field_c) == 0xc);
static_assert(offsetof(CAnimCtrl, field_10) == 0x10);
static_assert(offsetof(CAnimCtrl, field_24) == 0x24);
static_assert(offsetof(CAnimCtrl, field_28) == 0x28);
static_assert(offsetof(CAnimCtrl, field_30) == 0x30);
static_assert(offsetof(CAnimCtrl, channels) + 12 == 0x54);
static_assert(offsetof(CAnimCtrl, field_58) == 0x58);
static_assert(offsetof(CAnimCtrl, field_5c) == 0x5c);
static_assert(offsetof(CAnimCtrl, field_74) == 0x74);
static_assert(offsetof(CAnimCtrl, field_78) == 0x78);
static_assert(offsetof(CAnimCtrl, field_7c) == 0x7c);
#endif
}  // namespace nfs::anim
