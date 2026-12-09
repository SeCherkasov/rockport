#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/mixer/audio_channel_levels.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void StoreRatioAndComplement(void*, const int*);
}
namespace nfs::sweep16 {
void ListRemove_824540(void**, void*);
}
namespace nfs::audio {
void Insert_824500(void**, void*);
namespace {
using Half = unsigned short __attribute__((may_alias));

bool BelowUnity(volatile unsigned* input, unsigned& channel) {
    unsigned short flags;
    // Native loads level before it reads the channel, including unordered.
    asm volatile("flds 4(%[input])\n\tmov (%[input]),%%ecx\n\t"
                 "fcomps %[unity]\n\tfnstsw %%ax"
        : "=&a"(flags), "=&c"(channel)
        : [input] "r"(input), [unity] "m"(
            *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface)))
        : "memory", "st");
    return (flags & 0x500u) == 0x100u;
}
}

unsigned AudioChannelLevels::SetIncoming(volatile unsigned* input) {
    unsigned channel;
    const bool needsStage = BelowUnity(input, channel);
    const unsigned offset = channel * 0x5cu;
    const unsigned table = *reinterpret_cast<volatile unsigned*>(NFS_ADDR(MixerWorkingSetState().recordTable));
    auto* const fields = reinterpret_cast<volatile AudioChannelLevelState*>(table + offset);
    if (needsStage) {
        if (fields->levelStage == nullptr) {
            auto* const made = static_cast<OnePoleFilterState*>(AudioRecordArena::Allocate(0x28));
            fields->levelStage = made;
            static_cast<volatile OnePoleFilterState*>(made)->releaseEntry = 0;
            static_cast<volatile OnePoleFilterState*>(fields->levelStage)->size = 0x28;
            static_cast<volatile OnePoleFilterState*>(fields->levelStage)->sourceFlag = 0;
            OnePoleFilterStage::Initialize(fields->levelStage);
            void* const node = fields->levelStage;
            Insert_824500(const_cast<void**>(&fields->stageChain), node);
        }
        const unsigned rate = *reinterpret_cast<volatile Half*>(NFS_ADDR(AudioSettingsState().page.format.rate));
        input[0] = rate;
        int parameters[3];
        parameters[1] = __builtin_bit_cast(int, rate << 8);
        // Actual S4 and S8 are the native integer and F32 scratch homes.
        // FISTP uses the current control word; the product rounds to F32 first.
        asm volatile("fildl (%[input])\n\tfmuls 4(%[input])\n\t"
                     "fstps 4(%[input])\n\tflds 4(%[input])\n\tfistpl (%[input])"
            : : [input] "r"(input) : "memory", "st");
        parameters[0] = __builtin_bit_cast(int, input[0] << 7);
        parameters[2] = 0x100;
        auto* const node = fields->levelStage;
        math::StoreRatioAndComplement(node, parameters);
        // Native 824F40 holds this node in EAX through the entire provider.
        return reinterpret_cast<unsigned>(node);
    }
    auto* const node = fields->levelStage;
    if (node == nullptr) return 0;
    sweep16::ListRemove_824540(const_cast<void**>(&fields->stageChain), node);
    void* const reply = AudioRecordArena::ReleaseBlock(fields->levelStage);
    fields->levelStage = nullptr;
    return reinterpret_cast<unsigned>(reply);
}

unsigned AudioChannelLevels::Set(int, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SetIncoming) : "memory");
}

unsigned AudioChannelLevels::SetGroupIncoming(volatile unsigned* input) {
    unsigned rate;
    AudioChannelGroup* list;
    unsigned count;
    // The original value is loaded before S8 becomes rate scratch. The list
    // and initial count are read before that same cell receives the F32 level.
    asm volatile("fildl 4(%[input])\n\tmovzwl %[rate],%%eax\n\t"
                 "mov %%eax,4(%[input])\n\tfildl 4(%[input])\n\t"
                 "mov (%[input]),%%edx\n\tmovzbl (%%edx),%%ecx\n\t"
                 "fmuls %[scale]\n\tfdivrp %%st,%%st(1)\n\tfstps 4(%[input])"
        : "=&a"(rate), "=&d"(list), "=&c"(count)
        : [input] "r"(input),
          [rate] "m"(*reinterpret_cast<volatile Half*>(NFS_ADDR(AudioSettingsState().page.format.rate))),
          [scale] "m"(
              *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf)))
        : "memory", "st", "st(1)");
    if (count == 0) return rate;
    using Channel = short __attribute__((may_alias));
    auto* member = reinterpret_cast<volatile Channel*>(reinterpret_cast<unsigned>(list) + 4u);
    int done = 0;
    do {
        const int channel = *member;
        float level;
        // Native FLD/FSTP copying also quiets an inherited signalling NaN.
        asm volatile("flds 4(%[input])\n\tfstps %[level]"
            : [level] "=m"(level) : [input] "r"(input) : "memory", "st");
        Set(channel, level);
        count = static_cast<volatile AudioChannelGroup*>(list)->count;
        ++done;
        ++member;
    } while (done < static_cast<int>(count));
    return count;
}

unsigned AudioChannelLevels::SetGroup(AudioChannelGroup*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SetGroupIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0082615f, nfs::audio::AudioChannelLevels::Set);
NFS_DIAGNOSTIC_CODE(0x0082615f, nfs::audio::AudioChannelLevels::Set);
NFS_BIND_CODE(0x00823606, nfs::audio::AudioChannelLevels::SetGroup);
NFS_DIAGNOSTIC_CODE(0x00823606, nfs::audio::AudioChannelLevels::SetGroup);
