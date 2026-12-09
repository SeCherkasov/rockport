#include "game/math/legacy/native_leaves.h"
#include "game/math/scalar/integer_conversion.h"
#if defined(__i386__)
#include "core/fill.h"
#endif

namespace nfs::math {
Calculation NFS_THISCALL MapLinear_653f20(void* self, float value) {
    return WithPrecision([&]<class Real>() -> Calculation {
        const float* const line = static_cast<const float*>(self);
        return Real(value) * line[0] + line[1];
    });
}
int RoundScaled_654010(float value) {
    return WithPrecision([&]<class Real>() {
        // 0x00654010: 3600 and 0.5 are exact binary32 constants.
        return IntegerConversion::ToInt32(Real(value) * Real(3600) + Real(0.5));
    });
}
void CopyMatrix4x4(const float* source, float* destination) {
#if defined(__i386__)
    ::nfs::CopyWords(destination, source, 0x10u);
#else
    // REP MOVSD visits ascending words, also for partially overlapping buffers.
    // Every word moves raw; the matrix copy that quiets sNaNs has a different ABI.
    using Word = unsigned __attribute__((may_alias));
    const volatile Word* in = reinterpret_cast<const volatile Word*>(source);
    volatile Word* out = reinterpret_cast<volatile Word*>(destination);
    for (unsigned i = 0; i < 16; ++i) out[i] = in[i];
#endif
}

void NFS_THISCALL PrepareThreeStepBlocks(void* self) {
    WithPrecision([&]<class Real>() {
        using Word = unsigned __attribute__((may_alias));
        auto* const values = static_cast<float*>(self);
        auto* const words = static_cast<Word*>(self);
        for (unsigned base = 0; base <= 22; base += 11) {
            // 0x00472340 keeps span, sum and scaled span in x87 registers.
            // Only the two coefficient stores round to binary32.
            const Real span = Real(values[base + 2]) - values[base];
            const Real sum = Real(values[base + 1]) + values[base + 3];
            words[base + 6] = words[base + 1];
            words[base + 7] = words[base];
            values[base + 4] = sum - (span + span);
            const Real scaled = span * Real(3) - values[base + 3];
            values[base + 5] = scaled - (Real(values[base + 1]) + values[base + 1]);
        }
    });
}
}  // namespace nfs::math
