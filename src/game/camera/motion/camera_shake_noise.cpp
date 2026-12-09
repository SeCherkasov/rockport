#if defined(__i386__)
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "game/camera/motion/camera_shake_noise.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
namespace {
const volatile float& Unit() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}
const volatile float& NoiseScale() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(cameraShakeNoiseScale));
}
const volatile float& Half() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(cameraCurveHalfRecord));
}
long double LoadPosition(const volatile CameraNoiseWord& word) {
    long double value;
    asm volatile("flds %1" : "=t" (value) : "m" (word) : "memory");
    return value;
}
int LowSignedWord(long long value) {
    return __builtin_bit_cast(int, static_cast<unsigned>(value));
}
}

unsigned CameraShakeNoise::HashLattice(unsigned seed) {
    // All polynomial arithmetic wraps modulo 2^32, including seed+1.
    const unsigned mixed = seed ^ (seed << 13);
    const unsigned polynomial = mixed * mixed * 0x3d73u + 0xc0ae5u;
    return (polynomial * mixed - 0x2df722f3u) & 0x7fffffffu;
}

long double CameraShakeNoise::DecodeLattice(const volatile CameraNoiseWord& word) {
    long double value;
    asm volatile("fildl %[word]\n\tfmuls %[scale]\n\tfsubrs %[one]"
        : "=t" (value)
        : [word] "m" (word), [scale] "m" (NoiseScale()), [one] "m" (Unit())
        : "memory");
    return value;
}

long double CameraShakeNoise::FloorOperand(
    int truncated, const volatile CameraNoiseWord& position) {
    long double value;
    // Keep the original FCOM against the actual binary32 formal. Unordered
    // does not take the decrement; a rounded private float is insufficient.
    asm volatile(
        "fildl %[integer]\n\tfcoms %[position]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjne 1f\n\tfsubs %[one]\n\t1:"
        : "=t" (value)
        : [integer] "m" (truncated), [position] "m" (position), [one] "m" (Unit())
        : "eax", "cc", "memory");
    return value;
}

long double CameraShakeNoise::Fraction(
    int lattice, const volatile CameraNoiseWord& position) {
    long double fraction;
    asm volatile("fildl %[lattice]\n\tfsubrs %[position]"
        : "=t" (fraction) : [lattice] "m" (lattice), [position] "m" (position)
        : "memory");
    return fraction;
}

long double CameraShakeNoise::Blend(long double left, long double fraction,
                                    unsigned rightHash, volatile CameraNoiseWord& scratch) {
    long double result;
    // Preserve (1-f)*left + f*right grouping and both writes to the original
    // float formal. Neither lattice value nor f is narrowed to binary32.
    asm volatile(
        "fldt %[fraction]\n\tfldt %[left]\n\tflds %[one]\n\t"
        "fsub %%st(2),%%st\n\tmovl %[right],%[scratch]\n\t"
        "fmulp %%st,%%st(1)\n\tfildl %[scratch]\n\tfmuls %[scale]\n\t"
        "fsubrs %[one]\n\tfmul %%st(2),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfstp %%st(1)"
        : "=t" (result), [scratch] "+m" (scratch)
        : [fraction] "m" (fraction), [left] "m" (left), [right] "r" (rightHash),
          [one] "m" (Unit()), [scale] "m" (NoiseScale())
        : "st(1)", "st(2)", "memory");
    return result;
}

__attribute__((noipa)) long double CameraShakeNoise::LatticeIncoming(
    volatile CameraNoiseWord* incoming) {
    *incoming = HashLattice(*incoming);
    return DecodeLattice(*incoming);
}

__attribute__((noipa)) long double CameraShakeNoise::InterpolateIncoming(
    volatile CameraNoiseWord* incoming) {
    const int truncated = LowSignedWord(math::IntegerConversion::ToInt64(LoadPosition(*incoming)));
    const int lattice = LowSignedWord(math::IntegerConversion::ToInt64(FloorOperand(truncated, *incoming)));
    const long double fraction = Fraction(lattice, *incoming);
    const unsigned seed = __builtin_bit_cast(unsigned, lattice);
    const unsigned leftHash = HashLattice(seed);
    const unsigned rightHash = HashLattice(seed + 1u);
    *incoming = leftHash;
    const long double left = DecodeLattice(*incoming);
    return Blend(left, fraction, rightHash, *incoming);
}

__attribute__((noipa)) float CameraShakeNoise::AccumulateIncoming(
    const volatile CameraNoiseWord* incoming) {
    volatile float frequency = 1.0f;
    volatile float amplitude = 1.0f;
    volatile float sum = 0.0f;
    for (unsigned octave = 0; octave != 6; ++octave) {
        volatile CameraNoiseWord sample;
        asm volatile("flds %[frequency]\n\tfmuls %[position]\n\tfstps %[sample]"
            : [sample] "=m" (sample)
            : [frequency] "m" (frequency), [position] "m" (*incoming)
            : "st", "memory");
        const long double noise = InterpolateIncoming(&sample);
        // The product stays wide until adding the previous binary32 sum.
        asm volatile("fldt %[noise]\n\tfmuls %[amplitude]\n\t"
                     "fadds %[sum]\n\tfstps %[sum]"
            : [sum] "+m" (sum)
            : [noise] "m" (noise), [amplitude] "m" (amplitude)
            : "st", "memory");
        asm volatile("flds %[frequency]\n\tfadd %%st,%%st\n\tfstps %[frequency]\n\t"
                     "flds %[amplitude]\n\tfmuls %[half]\n\tfstps %[amplitude]"
            : [frequency] "+m" (frequency), [amplitude] "+m" (amplitude)
            : [half] "m" (Half()) : "st", "memory");
    }
    return sum;
}

// Only the original incoming cell transport belongs in these fronts. The
// integer polynomial, interpolation stages and octave loop live above.
__attribute__((naked, noipa)) long double CameraShakeNoise::Lattice(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i" (&LatticeIncoming) : "memory");
}
__attribute__((naked, noipa)) long double CameraShakeNoise::Interpolated(float) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i" (&InterpolateIncoming) : "memory");
}
__attribute__((naked, noipa)) float CameraShakeNoise::Fractal(float) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i" (&AccumulateIncoming) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00467250, nfs::camera::CameraShakeNoise::Lattice);
NFS_DIAGNOSTIC_CODE(0x00467250, nfs::camera::CameraShakeNoise::Lattice);
NFS_BIND_CODE(0x00467290, nfs::camera::CameraShakeNoise::Interpolated);
NFS_DIAGNOSTIC_CODE(0x00467290, nfs::camera::CameraShakeNoise::Interpolated);
NFS_BIND_CODE(0x00467350, nfs::camera::CameraShakeNoise::Fractal);
NFS_DIAGNOSTIC_CODE(0x00467350, nfs::camera::CameraShakeNoise::Fractal);
#endif
