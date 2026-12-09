#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/legacy/cpathline.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Word = cPathLine::Word;
typedef float AliasFloat __attribute__((may_alias));

// A view of the native parallel stage arrays. Index arithmetic deliberately
// wraps in 32 bits; neither this operation nor the original bounds the index.
class StageState {
public:
    explicit StageState(void* object) : bytes_(static_cast<unsigned char*>(object)) {}
    Word Read(unsigned offset) const {
        return *reinterpret_cast<volatile Word*>(bytes_ + offset);
    }
    void Write(unsigned offset, Word word) const {
        *reinterpret_cast<volatile Word*>(bytes_ + offset) = word;
    }
    unsigned char Byte(unsigned offset) const {
        return *reinterpret_cast<volatile unsigned char*>(bytes_ + offset);
    }
    void WriteByte(unsigned offset, unsigned char value) const {
        *reinterpret_cast<volatile unsigned char*>(bytes_ + offset) = value;
    }
    float Float(unsigned offset) const {
        return *reinterpret_cast<volatile AliasFloat*>(bytes_ + offset);
    }
    void WriteFloat(unsigned offset, float value) const {
        Write(offset, __builtin_bit_cast(unsigned, value));
    }
    float Duration(unsigned index) const { return Float(0x04u + index * 4u); }
    float Start(unsigned index) const { return Float(0x1cu + index * 4u); }
    float Finish(unsigned index) const { return Float(0x34u + index * 4u); }
private:
    unsigned char* bytes_;
};

float Constant(unsigned address) {
    return *reinterpret_cast<const volatile AliasFloat*>(address);
}

__attribute__((always_inline)) inline void AdvanceCompletedStage(
    const StageState& state, unsigned index, unsigned count, long double moved) {
    const unsigned endWord = state.Read(0x34u + index * 4u);
    state.Write(0x74, endWord);
    const int last = __builtin_bit_cast(int, count - 1u);
    if (__builtin_bit_cast(int, index) >= last) {
        state.WriteByte(0x78, 1);
        return;
    }
    const long double remaining = moved - state.Duration(index);
    const unsigned next = index + 1u;
    state.Write(0x70, next);
    state.WriteFloat(0, static_cast<float>(remaining));
    if (state.Byte(0x4cu + next) != 0) {
        const unsigned previousEnd = state.Read(0x30u + next * 4u);
        state.Write(0x1cu + next * 4u, previousEnd);
    }
}

__attribute__((always_inline)) inline float BorrowDuration(
    const StageState& state, unsigned index, volatile Word* incoming) {
    // The native ease-in/ease-out paths use the original argument as scratch.
    // The divide reads that same word after the store, including any aliasing.
    incoming[0] = state.Read(0x04u + index * 4u);
    return __builtin_bit_cast(float, static_cast<unsigned>(incoming[0]));
}

__attribute__((always_inline)) inline void EvaluateStage(
    const StageState& state, unsigned index, long double moved,
    volatile Word* incoming) {
    const unsigned shape = state.Read(0x54u + index * 4u);
    if (shape == 1) {
        const float duration = BorrowDuration(state, index, incoming);
        const long double part = moved / duration;
        const float finish = state.Finish(index);
        const float start = state.Start(index);
        const long double delta = static_cast<long double>(finish) - start;
        state.WriteFloat(0x74, static_cast<float>(delta * part * part + state.Start(index)));
        return;
    }
    if (shape == 2) {
        const float duration = BorrowDuration(state, index, incoming);
        const long double part = moved *
            (static_cast<long double>(Constant(NFS_AT(sharedUnitAndBaseInterface))) / duration) -
            Constant(NFS_AT(sharedUnitAndBaseInterface));
        const long double weight = Constant(NFS_AT(sharedUnitAndBaseInterface)) - part * part;
        const float finish = state.Finish(index);
        const float start = state.Start(index);
        const long double delta = static_cast<long double>(finish) - start;
        state.WriteFloat(0x74, static_cast<float>(weight * delta + state.Start(index)));
        return;
    }

    const float finish = state.Finish(index);
    const float start = state.Start(index);
    const long double delta = static_cast<long double>(finish) - start;
    if (shape == 5) {
        // Native stores the reach as binary32 before integer conversion/sample.
        // This is the original push-ECX slot at S-4, not a relocated local.
        // The callback can observe it; the native final pop also restores it.
        incoming[-2] = __builtin_bit_cast(unsigned, static_cast<float>(delta));
        int asked = ::nfs::math::IntegerConversion::ToInt32(
            moved / state.Duration(index) * Constant(NFS_AT(rdata_008969BC)));
        if (asked <= 0) asked = 0;
        else if (asked > 0x7fff) asked = 0x7fff;
        const int sampled = ::nfs::CodeAt<int(int, int, int)>(0x004e42a0u)(3, asked, 0);
        // Index is reloaded after the callback but held across this scratch
        // store. The native FILD then reads the original argument afresh.
        const unsigned freshIndex = state.Read(0x70);
        incoming[0] = static_cast<unsigned>(sampled);
        const int integer = __builtin_bit_cast(int, static_cast<unsigned>(incoming[0]));
        const long double scaled = static_cast<long double>(integer) *
            Constant(NFS_AT(sharedSigned16NormalizationScale)) *
            __builtin_bit_cast(float, static_cast<unsigned>(incoming[-2]));
        state.WriteFloat(0x74, static_cast<float>(scaled + state.Start(freshIndex)));
        return;
    }
    const long double part = moved / state.Duration(index);
    state.WriteFloat(0x74, static_cast<float>(delta * part + state.Start(index)));
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
void cPathLine::UpdateIncoming(void* object, volatile Word* incoming) {
    const StageState state(object);
    if (state.Byte(0x78) != 0) return;
    const unsigned count = state.Read(0x6c);
    if (count == 0) return;
    const float step = __builtin_bit_cast(float, static_cast<unsigned>(incoming[0]));
    const unsigned index = state.Read(0x70);
    const long double moved = static_cast<long double>(step) + state.Float(0);
    // Keep the extended sum alive after publishing its binary32 image.
    state.WriteFloat(0, static_cast<float>(moved));
    if (moved > state.Duration(index)) {
        AdvanceCompletedStage(state, index, count, moved);
        return;
    }
    EvaluateStage(state, index, moved, incoming);
}

__attribute__((naked)) void NFS_THISCALL cPathLine::Update(void*, float) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1,-8\n\t"
        "leal 8(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
        "ret $4\n\t"
        : : [body] "i"(&cPathLine::UpdateIncoming) : "memory");
}

} // namespace nfs::audio
NFS_BIND_CODE(0x004b0120, nfs::audio::cPathLine::Update);
NFS_DIAGNOSTIC_CODE(0x004b0120, nfs::audio::cPathLine::Update);

#endif
