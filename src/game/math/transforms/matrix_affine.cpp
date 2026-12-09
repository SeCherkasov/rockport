#include "game/math/calculation.h"
#include "game/math/transforms/transform.h"

#include <bit>
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {
namespace {
using RawWord = unsigned __attribute__((may_alias));

unsigned Word(const volatile float* input, unsigned index) {
    return reinterpret_cast<const volatile RawWord*>(input)[index];
}
void PutWord(volatile float* output, unsigned index, unsigned value) {
    reinterpret_cast<volatile RawWord*>(output)[index] = value;
}
}  // namespace

#if defined(__x86_64__)
void Matrix4::AccumulateAffine(float scale, const Matrix4& other) {
    WithPrecision([&]<class Real> {
    const auto* input = reinterpret_cast<const volatile float*>(&other);
    auto* output = reinterpret_cast<volatile float*>(this);
    for (unsigned row = 0; row != 4; ++row) {
        for (unsigned column = 0; column != 3; ++column) {
            const unsigned index = row * 4 + column;
            Real value = Real(scale) * input[index];
            value += output[index];
            output[index] = static_cast<float>(value);
        }
    }
    });
}

unsigned Matrix4::ChangeSceneBasis(Matrix4& result) const {
    const auto* input = reinterpret_cast<const volatile float*>(this);
    // Retain native read/publication groups, not a whole-matrix snapshot.
    // Volatile widening quiets signalling NaNs; W stays raw.
    const volatile Calculation secondY = input[5];
    const unsigned secondW = Word(input, 7);
    const volatile Calculation negativeSecondZ = -static_cast<Calculation>(input[6]);
    const unsigned thirdW = Word(input, 11);
    const volatile float negativeSecondX = static_cast<float>(-static_cast<Calculation>(input[4]));
    auto* output = reinterpret_cast<volatile float*>(&result);
    const volatile Calculation thirdZ = input[10];
    const volatile Calculation thirdX = input[8];
    const volatile Calculation negativeThirdY = -static_cast<Calculation>(input[9]);
    PutWord(output, 7, thirdW);
    output[4] = static_cast<float>(negativeThirdY);
    output[5] = static_cast<float>(thirdZ);
    output[6] = static_cast<float>(thirdX);

    const unsigned firstW = Word(input, 3);
    const volatile Calculation firstZ = input[2];
    const volatile Calculation firstX = input[0];
    const volatile Calculation negativeFirstY = -static_cast<Calculation>(input[1]);
    PutWord(output, 11, firstW);
    output[8] = static_cast<float>(negativeFirstY);
    output[9] = static_cast<float>(firstZ);
    output[10] = static_cast<float>(firstX);
    PutWord(output, 2, std::bit_cast<unsigned>(negativeSecondX));
    output[0] = static_cast<float>(secondY);
    PutWord(output, 3, secondW);
    output[1] = static_cast<float>(negativeSecondZ);

    const unsigned fourthW = Word(input, 15);
    const volatile Calculation fourthZ = input[14];
    const volatile Calculation fourthX = input[12];
    const volatile Calculation negativeFourthY = -static_cast<Calculation>(input[13]);
    PutWord(output, 15, fourthW);
    output[12] = static_cast<float>(negativeFourthY);
    output[13] = static_cast<float>(fourthZ);
    output[14] = static_cast<float>(fourthX);
    return fourthW;
}

void NFS_THISCALL AccumulateScaledMatrix(float* self, float scale, const float* other) {
    reinterpret_cast<Matrix4*>(self)->AccumulateAffine(scale, *reinterpret_cast<const Matrix4*>(other));
}
unsigned ChangeBasis(float* result, const float* source) {
    return reinterpret_cast<const Matrix4*>(source)->ChangeSceneBasis(*reinterpret_cast<Matrix4*>(result));
}
#else
void Matrix4::AccumulateAffine(float scale, const Matrix4& other) {
    const volatile unsigned words[] = {
        std::bit_cast<unsigned>(scale), reinterpret_cast<unsigned>(&other)};
    AccumulateAffineArguments(this, words);
}

void Matrix4::AccumulateAffineArguments(Matrix4* self,
                                        const volatile unsigned* words) {
    const auto* cells = reinterpret_cast<const volatile RawWord*>(words);
    const auto* input = reinterpret_cast<const volatile float*>(cells[1]);
    auto* output = reinterpret_cast<volatile float*>(self);
    for (unsigned row = 0; row != 4; ++row) {
        for (unsigned column = 0; column != 3; ++column) {
            const unsigned index = row * 4 + column;
            // Native reloads the physical scale cell after each output. It
            // can overlap either matrix, as can the two matrix spans.
            Calculation value = std::bit_cast<float>(cells[0]);
            value *= input[index];
            value += output[index];
            output[index] = static_cast<float>(value);
        }
    }
}

unsigned Matrix4::ChangeSceneBasis(Matrix4& result) const {
    volatile unsigned words[] = {
        reinterpret_cast<unsigned>(&result), reinterpret_cast<unsigned>(this)};
    return ChangeSceneBasisArguments(words);
}

unsigned Matrix4::ChangeSceneBasisArguments(volatile unsigned* words) {
    auto* const cells = reinterpret_cast<volatile RawWord*>(words);
    const auto* input = reinterpret_cast<const volatile float*>(cells[1]);
    // Retain native read/publication groups, not a whole-matrix snapshot.
    // Volatile FP staging retains x87 loads and NaN quieting; W stays raw.
    const volatile Calculation secondY = input[5];
    const unsigned secondW = Word(input, 7);
    const volatile Calculation negativeSecondZ = -static_cast<Calculation>(input[6]);
    const unsigned thirdW = Word(input, 11);
    const volatile float negativeSecondX = static_cast<float>(-static_cast<Calculation>(input[4]));
    auto* output = reinterpret_cast<volatile float*>(cells[0]);
    cells[1] = thirdW;
    const volatile Calculation thirdZ = input[10];
    const volatile Calculation thirdX = input[8];
    const volatile Calculation negativeThirdY = -static_cast<Calculation>(input[9]);
    PutWord(output, 7, thirdW);
    output[4] = static_cast<float>(negativeThirdY);
    output[5] = static_cast<float>(thirdZ);
    output[6] = static_cast<float>(thirdX);

    const unsigned firstW = Word(input, 3);
    const volatile Calculation firstZ = input[2];
    cells[1] = firstW;
    const volatile Calculation firstX = input[0];
    const volatile Calculation negativeFirstY = -static_cast<Calculation>(input[1]);
    PutWord(output, 11, firstW);
    output[8] = static_cast<float>(negativeFirstY);
    output[9] = static_cast<float>(firstZ);
    output[10] = static_cast<float>(firstX);
    PutWord(output, 2, std::bit_cast<unsigned>(negativeSecondX));
    output[0] = static_cast<float>(secondY);
    PutWord(output, 3, secondW);
    output[1] = static_cast<float>(negativeSecondZ);

    const unsigned fourthW = Word(input, 15);
    const volatile Calculation fourthZ = input[14];
    cells[1] = fourthW;
    const volatile Calculation fourthX = input[12];
    const volatile Calculation negativeFourthY = -static_cast<Calculation>(input[13]);
    PutWord(output, 15, fourthW);
    output[12] = static_cast<float>(negativeFourthY);
    output[13] = static_cast<float>(fourthZ);
    output[14] = static_cast<float>(fourthX);
    return fourthW;
}

struct MatrixAffineEntries {
    __attribute__((used, noinline)) static void Accumulate(
            Matrix4* self, const volatile unsigned* words) {
        Matrix4::AccumulateAffineArguments(self, words);
    }
    __attribute__((used, noinline)) static unsigned ChangeBasis(
            volatile unsigned* words) {
        return Matrix4::ChangeSceneBasisArguments(words);
    }
};

// Borrow incoming cells: the scale is reread and the source cell doubles as
// raw-word scratch in the original. C++ callers use the owned public API.
__attribute__((naked)) void NFS_THISCALL AccumulateScaledMatrix(float*, float,
                                                               const float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&MatrixAffineEntries::Accumulate));
}

__attribute__((naked)) unsigned ChangeBasis(float*, const float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&MatrixAffineEntries::ChangeBasis));
}

#endif

}  // namespace nfs::math

NFS_BIND_CODE(0x00493f50, nfs::math::AccumulateScaledMatrix);
NFS_DIAGNOSTIC_CODE(0x00493f50, nfs::math::AccumulateScaledMatrix);
NFS_BIND_CODE(0x0045e1a0, nfs::math::ChangeBasis);
NFS_DIAGNOSTIC_CODE(0x0045e1a0, nfs::math::ChangeBasis);
