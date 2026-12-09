#if defined(__x86_64__)
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/fixedangle.h"
#include <bit>
#include <cstddef>
#include <cstdint>
namespace nfs::math {
namespace {
struct ArcSineSample {
    unsigned short angle;
    unsigned short padding;
    float slope;
};
static_assert(sizeof(ArcSineSample) == 8);
static_assert(offsetof(ArcSineSample, slope) == 4);

// Preserve the original float bits, including the stored endpoint.
constexpr ArcSineSample kArcSineSamples[] = {
    {0x0000, 0, __builtin_bit_cast(float, 0x3e230553u)},
    {0x0146, 0, __builtin_bit_cast(float, 0x3e231f8au)},
    {0x028c, 0, __builtin_bit_cast(float, 0x3e236e2fu)},
    {0x03d3, 0, __builtin_bit_cast(float, 0x3e23f141u)},
    {0x051b, 0, __builtin_bit_cast(float, 0x3e24a8c1u)},
    {0x0664, 0, __builtin_bit_cast(float, 0x3e257a78u)},
    {0x07af, 0, __builtin_bit_cast(float, 0x3e266666u)},
    {0x08fc, 0, __builtin_bit_cast(float, 0x3e27a0f9u)},
    {0x0a4b, 0, __builtin_bit_cast(float, 0x3e290ff9u)},
    {0x0b9d, 0, __builtin_bit_cast(float, 0x3e2ab368u)},
    {0x0cf3, 0, __builtin_bit_cast(float, 0x3e2c8b44u)},
    {0x0e4c, 0, __builtin_bit_cast(float, 0x3e2e978du)},
    {0x0fa9, 0, __builtin_bit_cast(float, 0x3e310cb3u)},
    {0x110b, 0, __builtin_bit_cast(float, 0x3e33d07du)},
    {0x1273, 0, __builtin_bit_cast(float, 0x3e36c8b4u)},
    {0x13e0, 0, __builtin_bit_cast(float, 0x3e3a43feu)},
    {0x1555, 0, __builtin_bit_cast(float, 0x3e3d3c36u)},
    {0x1612, 0, __builtin_bit_cast(float, 0x3e3f4880u)},
    {0x16d1, 0, __builtin_bit_cast(float, 0x3e418937u)},
    {0x1793, 0, __builtin_bit_cast(float, 0x3e43e426u)},
    {0x1857, 0, __builtin_bit_cast(float, 0x3e467382u)},
    {0x191d, 0, __builtin_bit_cast(float, 0x3e491d15u)},
    {0x19e6, 0, __builtin_bit_cast(float, 0x3e4bfb16u)},
    {0x1ab2, 0, __builtin_bit_cast(float, 0x3e4f27bbu)},
    {0x1b81, 0, __builtin_bit_cast(float, 0x3e5288ceu)},
    {0x1c54, 0, __builtin_bit_cast(float, 0x3e561e4fu)},
    {0x1d2a, 0, __builtin_bit_cast(float, 0x3e5a0275u)},
    {0x1e04, 0, __builtin_bit_cast(float, 0x3e5e353fu)},
    {0x1ee2, 0, __builtin_bit_cast(float, 0x3e62d0e5u)},
    {0x1fc5, 0, __builtin_bit_cast(float, 0x3e67bb30u)},
    {0x20ad, 0, __builtin_bit_cast(float, 0x3e6d288du)},
    {0x219a, 0, __builtin_bit_cast(float, 0x3e733333u)},
    {0x228d, 0, __builtin_bit_cast(float, 0x3e780347u)},
    {0x2309, 0, __builtin_bit_cast(float, 0x3e7b98c8u)},
    {0x2387, 0, __builtin_bit_cast(float, 0x3e7f2e49u)},
    {0x2407, 0, __builtin_bit_cast(float, 0x3e818937u)},
    {0x2488, 0, __builtin_bit_cast(float, 0x3e839581u)},
    {0x250c, 0, __builtin_bit_cast(float, 0x3e85bc02u)},
    {0x2591, 0, __builtin_bit_cast(float, 0x3e8809d5u)},
    {0x2619, 0, __builtin_bit_cast(float, 0x3e8a7efau)},
    {0x26a4, 0, __builtin_bit_cast(float, 0x3e8d1b71u)},
    {0x2731, 0, __builtin_bit_cast(float, 0x3e8fec57u)},
    {0x27c1, 0, __builtin_bit_cast(float, 0x3e92e48fu)},
    {0x2854, 0, __builtin_bit_cast(float, 0x3e961e4fu)},
    {0x28ea, 0, __builtin_bit_cast(float, 0x3e99999au)},
    {0x2984, 0, __builtin_bit_cast(float, 0x3e9d6388u)},
    {0x2a21, 0, __builtin_bit_cast(float, 0x3ea17c1cu)},
    {0x2ac2, 0, __builtin_bit_cast(float, 0x3ea5f06fu)},
    {0x2b68, 0, __builtin_bit_cast(float, 0x3ea9930cu)},
    {0x2bbd, 0, __builtin_bit_cast(float, 0x3eac2268u)},
    {0x2c13, 0, __builtin_bit_cast(float, 0x3eaed917u)},
    {0x2c6b, 0, __builtin_bit_cast(float, 0x3eb1b717u)},
    {0x2cc4, 0, __builtin_bit_cast(float, 0x3eb4bc6au)},
    {0x2d1e, 0, __builtin_bit_cast(float, 0x3eb7e910u)},
    {0x2d7a, 0, __builtin_bit_cast(float, 0x3ebb4a23u)},
    {0x2dd8, 0, __builtin_bit_cast(float, 0x3ebedfa4u)},
    {0x2e37, 0, __builtin_bit_cast(float, 0x3ec2b6aeu)},
    {0x2e98, 0, __builtin_bit_cast(float, 0x3ec6c227u)},
    {0x2efc, 0, __builtin_bit_cast(float, 0x3ecb295fu)},
    {0x2f61, 0, __builtin_bit_cast(float, 0x3ecfd220u)},
    {0x2fc9, 0, __builtin_bit_cast(float, 0x3ed4e3bdu)},
    {0x3034, 0, __builtin_bit_cast(float, 0x3eda511au)},
    {0x30a1, 0, __builtin_bit_cast(float, 0x3ee04189u)},
    {0x3111, 0, __builtin_bit_cast(float, 0x3ee6c227u)},
    {0x3184, 0, __builtin_bit_cast(float, 0x3eebfb16u)},
    {0x31bf, 0, __builtin_bit_cast(float, 0x3eefaaceu)},
    {0x31fb, 0, __builtin_bit_cast(float, 0x3ef39c0fu)},
    {0x3238, 0, __builtin_bit_cast(float, 0x3ef7b4a2u)},
    {0x3276, 0, __builtin_bit_cast(float, 0x3efc0ebfu)},
    {0x32b5, 0, __builtin_bit_cast(float, 0x3f004ea5u)},
    {0x32f5, 0, __builtin_bit_cast(float, 0x3f02bd3cu)},
    {0x3337, 0, __builtin_bit_cast(float, 0x3f055326u)},
    {0x3379, 0, __builtin_bit_cast(float, 0x3f0809d5u)},
    {0x33bd, 0, __builtin_bit_cast(float, 0x3f0afb7fu)},
    {0x3403, 0, __builtin_bit_cast(float, 0x3f0e1b09u)},
    {0x344a, 0, __builtin_bit_cast(float, 0x3f11758eu)},
    {0x3493, 0, __builtin_bit_cast(float, 0x3f15119du)},
    {0x34dd, 0, __builtin_bit_cast(float, 0x3f18f5c3u)},
    {0x352a, 0, __builtin_bit_cast(float, 0x3f1d2f1bu)},
    {0x3578, 0, __builtin_bit_cast(float, 0x3f21d14eu)},
    {0x35c9, 0, __builtin_bit_cast(float, 0x3f258e22u)},
    {0x35f2, 0, __builtin_bit_cast(float, 0x3f283127u)},
    {0x361d, 0, __builtin_bit_cast(float, 0x3f2afb7fu)},
    {0x3647, 0, __builtin_bit_cast(float, 0x3f2de69bu)},
    {0x3673, 0, __builtin_bit_cast(float, 0x3f30ff97u)},
    {0x369f, 0, __builtin_bit_cast(float, 0x3f344674u)},
    {0x36cc, 0, __builtin_bit_cast(float, 0x3f37bb30u)},
    {0x36fa, 0, __builtin_bit_cast(float, 0x3f3b645au)},
    {0x3729, 0, __builtin_bit_cast(float, 0x3f3f4880u)},
    {0x3759, 0, __builtin_bit_cast(float, 0x3f4374bcu)},
    {0x378a, 0, __builtin_bit_cast(float, 0x3f47e282u)},
    {0x37bb, 0, __builtin_bit_cast(float, 0x3f4cac08u)},
    {0x37ef, 0, __builtin_bit_cast(float, 0x3f51cac1u)},
    {0x3823, 0, __builtin_bit_cast(float, 0x3f5758e2u)},
    {0x3859, 0, __builtin_bit_cast(float, 0x3f5d5cfbu)},
    {0x3890, 0, __builtin_bit_cast(float, 0x3f63eab3u)},
    {0x38c9, 0, __builtin_bit_cast(float, 0x3f69374cu)},
    {0x38e6, 0, __builtin_bit_cast(float, 0x3f6cfaadu)},
    {0x3904, 0, __builtin_bit_cast(float, 0x3f70ebeeu)},
    {0x3922, 0, __builtin_bit_cast(float, 0x3f75182bu)},
    {0x3941, 0, __builtin_bit_cast(float, 0x3f7978d5u)},
    {0x3960, 0, __builtin_bit_cast(float, 0x3f7e1b09u)},
    {0x3980, 0, __builtin_bit_cast(float, 0x3f817f63u)},
    {0x39a0, 0, __builtin_bit_cast(float, 0x3f841bdau)},
    {0x39c1, 0, __builtin_bit_cast(float, 0x3f86dfa4u)},
    {0x39e3, 0, __builtin_bit_cast(float, 0x3f89d14eu)},
    {0x3a05, 0, __builtin_bit_cast(float, 0x3f8cf766u)},
    {0x3a29, 0, __builtin_bit_cast(float, 0x3f905879u)},
    {0x3a4d, 0, __builtin_bit_cast(float, 0x3f93fe5du)},
    {0x3a72, 0, __builtin_bit_cast(float, 0x3f97ec57u)},
    {0x3a98, 0, __builtin_bit_cast(float, 0x3f9c2f83u)},
    {0x3abf, 0, __builtin_bit_cast(float, 0x3fa0d4feu)},
    {0x3ae7, 0, __builtin_bit_cast(float, 0x3fa49518u)},
    {0x3afb, 0, __builtin_bit_cast(float, 0x3fa73eabu)},
    {0x3b10, 0, __builtin_bit_cast(float, 0x3faa0c4au)},
    {0x3b26, 0, __builtin_bit_cast(float, 0x3facfdf4u)},
    {0x3b3b, 0, __builtin_bit_cast(float, 0x3fb01a37u)},
    {0x3b51, 0, __builtin_bit_cast(float, 0x3fb3645au)},
    {0x3b68, 0, __builtin_bit_cast(float, 0x3fb6dc5du)},
    {0x3b7f, 0, __builtin_bit_cast(float, 0x3fba8c15u)},
    {0x3b96, 0, __builtin_bit_cast(float, 0x3fbe76c9u)},
    {0x3bae, 0, __builtin_bit_cast(float, 0x3fc2a305u)},
    {0x3bc6, 0, __builtin_bit_cast(float, 0x3fc71aa0u)},
    {0x3bdf, 0, __builtin_bit_cast(float, 0x3fcbe426u)},
    {0x3bf8, 0, __builtin_bit_cast(float, 0x3fd1096cu)},
    {0x3c12, 0, __builtin_bit_cast(float, 0x3fd69ad4u)},
    {0x3c2d, 0, __builtin_bit_cast(float, 0x3fdca234u)},
    {0x3c49, 0, __builtin_bit_cast(float, 0x3fe3367au)},
    {0x3c65, 0, __builtin_bit_cast(float, 0x3fe889a0u)},
    {0x3c74, 0, __builtin_bit_cast(float, 0x3fec4d01u)},
    {0x3c83, 0, __builtin_bit_cast(float, 0x3ff044d0u)},
    {0x3c92, 0, __builtin_bit_cast(float, 0x3ff4710du)},
    {0x3ca1, 0, __builtin_bit_cast(float, 0x3ff8d845u)},
    {0x3cb0, 0, __builtin_bit_cast(float, 0x3ffd7dbfu)},
    {0x3cc0, 0, __builtin_bit_cast(float, 0x40013405u)},
    {0x3cd0, 0, __builtin_bit_cast(float, 0x4003ced9u)},
    {0x3ce1, 0, __builtin_bit_cast(float, 0x40069446u)},
    {0x3cf2, 0, __builtin_bit_cast(float, 0x40098937u)},
    {0x3d03, 0, __builtin_bit_cast(float, 0x400cb0f2u)},
    {0x3d14, 0, __builtin_bit_cast(float, 0x4010154du)},
    {0x3d27, 0, __builtin_bit_cast(float, 0x4013b98cu)},
    {0x3d39, 0, __builtin_bit_cast(float, 0x4017a92au)},
    {0x3d4c, 0, __builtin_bit_cast(float, 0x401bedfau)},
    {0x3d5f, 0, __builtin_bit_cast(float, 0x40209518u)},
    {0x3d73, 0, __builtin_bit_cast(float, 0x40245879u)},
    {0x3d7e, 0, __builtin_bit_cast(float, 0x402703b0u)},
    {0x3d88, 0, __builtin_bit_cast(float, 0x4029d2f2u)},
    {0x3d93, 0, __builtin_bit_cast(float, 0x402cc63fu)},
    {0x3d9e, 0, __builtin_bit_cast(float, 0x402fe282u)},
    {0x3da9, 0, __builtin_bit_cast(float, 0x40332b02u)},
    {0x3db4, 0, __builtin_bit_cast(float, 0x4036a64cu)},
    {0x3dbf, 0, __builtin_bit_cast(float, 0x403a5604u)},
    {0x3dcb, 0, __builtin_bit_cast(float, 0x403e425bu)},
    {0x3dd7, 0, __builtin_bit_cast(float, 0x4042703bu)},
    {0x3de3, 0, __builtin_bit_cast(float, 0x4046e7d5u)},
    {0x3def, 0, __builtin_bit_cast(float, 0x404bb2ffu)},
    {0x3dfc, 0, __builtin_bit_cast(float, 0x4050d9e8u)},
    {0x3e09, 0, __builtin_bit_cast(float, 0x40566cf4u)},
    {0x3e17, 0, __builtin_bit_cast(float, 0x405c75f7u)},
    {0x3e24, 0, __builtin_bit_cast(float, 0x40630be1u)},
    {0x3e33, 0, __builtin_bit_cast(float, 0x40685d64u)},
    {0x3e3a, 0, __builtin_bit_cast(float, 0x406c240bu)},
    {0x3e41, 0, __builtin_bit_cast(float, 0x40701bdau)},
    {0x3e49, 0, __builtin_bit_cast(float, 0x407449bau)},
    {0x3e50, 0, __builtin_bit_cast(float, 0x4078af4fu)},
    {0x3e58, 0, __builtin_bit_cast(float, 0x407d54cau)},
    {0x3e60, 0, __builtin_bit_cast(float, 0x4081205cu)},
    {0x3e68, 0, __builtin_bit_cast(float, 0x4083bc02u)},
    {0x3e70, 0, __builtin_bit_cast(float, 0x40868241u)},
    {0x3e79, 0, __builtin_bit_cast(float, 0x40897732u)},
    {0x3e81, 0, __builtin_bit_cast(float, 0x408c9fbeu)},
    {0x3e8a, 0, __builtin_bit_cast(float, 0x40900347u)},
    {0x3e93, 0, __builtin_bit_cast(float, 0x4093a92au)},
    {0x3e9c, 0, __builtin_bit_cast(float, 0x409798c8u)},
    {0x3ea6, 0, __builtin_bit_cast(float, 0x409bde6au)},
    {0x3eb0, 0, __builtin_bit_cast(float, 0x40a08659u)},
    {0x3eba, 0, __builtin_bit_cast(float, 0x40a449bau)},
    {0x3ebf, 0, __builtin_bit_cast(float, 0x40a6f5c3u)},
    {0x3ec4, 0, __builtin_bit_cast(float, 0x40a9c433u)},
    {0x3ec9, 0, __builtin_bit_cast(float, 0x40acb780u)},
    {0x3ecf, 0, __builtin_bit_cast(float, 0x40afd495u)},
    {0x3ed4, 0, __builtin_bit_cast(float, 0x40b31de7u)},
    {0x3eda, 0, __builtin_bit_cast(float, 0x40b6985fu)},
    {0x3edf, 0, __builtin_bit_cast(float, 0x40ba48e9u)},
    {0x3ee5, 0, __builtin_bit_cast(float, 0x40be346eu)},
    {0x3eeb, 0, __builtin_bit_cast(float, 0x40c26320u)},
    {0x3ef1, 0, __builtin_bit_cast(float, 0x40c6db8cu)},
    {0x3ef7, 0, __builtin_bit_cast(float, 0x40cba6b5u)},
    {0x3efe, 0, __builtin_bit_cast(float, 0x40d0ce70u)},
    {0x3f04, 0, __builtin_bit_cast(float, 0x40d660aau)},
    {0x3f0b, 0, __builtin_bit_cast(float, 0x40dc6b51u)},
    {0x3f12, 0, __builtin_bit_cast(float, 0x40e30069u)},
    {0x3f19, 0, __builtin_bit_cast(float, 0x40ea36e3u)},
    {0x3f20, 0, __builtin_bit_cast(float, 0x40f22824u)},
    {0x3f28, 0, __builtin_bit_cast(float, 0x40faf909u)},
    {0x3f30, 0, __builtin_bit_cast(float, 0x41026944u)},
    {0x3f38, 0, __builtin_bit_cast(float, 0x4107f7cfu)},
    {0x3f40, 0, __builtin_bit_cast(float, 0x410e4d6au)},
    {0x3f49, 0, __builtin_bit_cast(float, 0x41159ce0u)},
    {0x3f53, 0, __builtin_bit_cast(float, 0x411e2eb2u)},
    {0x3f5d, 0, __builtin_bit_cast(float, 0x41286ae8u)},
    {0x3f67, 0, __builtin_bit_cast(float, 0x4134f141u)},
    {0x3f72, 0, __builtin_bit_cast(float, 0x4144c361u)},
    {0x3f7f, 0, __builtin_bit_cast(float, 0x4159a3d7u)},
    {0x3f8c, 0, __builtin_bit_cast(float, 0x41770831u)},
    {0x3f9c, 0, __builtin_bit_cast(float, 0x41928312u)},
    {0x3fae, 0, __builtin_bit_cast(float, 0x41bef007u)},
    {0x3fc6, 0, __builtin_bit_cast(float, 0x42667b30u)},
    {0x3fff, 0, __builtin_bit_cast(float, 0xb99d4952u)},
};
static_assert(sizeof(kArcSineSamples) == 0x688);

constexpr unsigned short fixedAtanLow[] = {
        0x0000, 0x0145, 0x028b, 0x03ce, 0x0511, 0x0650, 0x078d, 0x08c6, 0x09fb,
        0x0b2b, 0x0c57, 0x0d7d, 0x0e9e, 0x0fb8, 0x10cd, 0x11dc, 0x12e4, 0x13e5,
        0x14e0, 0x15d4, 0x16c2, 0x17a9, 0x188a, 0x1964, 0x1a37, 0x1b05, 0x1bcc,
        0x1c8e, 0x1d49, 0x1dff, 0x1eaf, 0x1f5a, 0x1fff, 0x20a0, 0x213b, 0x21d2,
        0x2264, 0x22f2, 0x237b, 0x2401, 0x2482, 0x24ff, 0x2579, 0x25ee, 0x2661,
        0x26d0, 0x273c, 0x27a5, 0x280a, 0x286d, 0x28cd, 0x292b, 0x2986, 0x29de,
        0x2a34, 0x2a87, 0x2ad9, 0x2b28, 0x2b75, 0x2bc0, 0x2c09, 0x2c50, 0x2c96,
        0x2cd9, 0x2d1b, 0x2d5c, 0x2d9b, 0x2dd8, 0x2e14, 0x2e4e, 0x2e87, 0x2ebf,
        0x2ef5, 0x2f2a, 0x2f5e, 0x2f91, 0x2fc3, 0x2ff3, 0x3023, 0x3051, 0x307f,
        0x30ab, 0x30d7, 0x3101, 0x312b, 0x3154, 0x317c, 0x31a3, 0x31ca, 0x31ef,
        0x3214, 0x3239, 0x325c, 0x327f, 0x32a1, 0x32c3, 0x32e4, 0x3304, 0x3324,
        0x3343, 0x3361, 0x337f, 0x339d, 0x33ba, 0x33d6, 0x33f2, 0x340d, 0x3428,
        0x3443, 0x345d, 0x3477, 0x3490, 0x34a9, 0x34c1, 0x34d9, 0x34f1, 0x3508,
        0x351f, 0x3535, 0x354c, 0x3561, 0x3577, 0x358c, 0x35a1, 0x35b5, 0x35c9,
        0x35dd, 0x35f1, 0x3604, 0x0000, 0x0000, 0x0000};
constexpr unsigned short fixedAtanHigh[] = {
    0x0000, 0x09fb, 0x12e4, 0x1a37, 0x1fff, 0x2482, 0x280a, 0x2ad9, 0x2d1b,
    0x2ef5, 0x307f, 0x31ca, 0x32e4, 0x33d6, 0x34a9, 0x3561, 0x3604, 0x3695,
    0x3717, 0x378b, 0x37f5, 0x3854, 0x38ac, 0x38fb, 0x3945, 0x3989, 0x39c7,
    0x3a01, 0x3a37, 0x3a6a, 0x3a99, 0x3ac5, 0x3aee, 0x3b15, 0x3b3a, 0x3b5d,
    0x3b7d, 0x3b9c, 0x3bba, 0x3bd5, 0x3bf0, 0x3c09, 0x3c21, 0x3c38, 0x3c4e,
    0x3c63, 0x3c77, 0x3c8a, 0x3c9c, 0x3cae, 0x3cbf, 0x3ccf, 0x3cdf, 0x3cee,
    0x3cfc, 0x3d0a, 0x3d18, 0x3d25, 0x3d31, 0x3d3d, 0x3d49, 0x3d55, 0x3d60,
    0x3d6a, 0x3d74, 0x3d7e, 0x3d88, 0x3d92, 0x3d9b, 0x3da4, 0x3dac, 0x3db4,
    0x3dbd, 0x3dc5, 0x3dcc, 0x3dd4, 0x3ddb, 0x3de2, 0x3de9, 0x3df0, 0x3df6,
    0x3dfd, 0x3e03, 0x3e09, 0x3e0f, 0x3e15, 0x3e1b, 0x3e20, 0x3e26, 0x3e2b,
    0x3e30, 0x3e35, 0x3e3a, 0x3e3f, 0x3e44, 0x3e49, 0x3e4d, 0x3e52, 0x3e56,
    0x3e5a, 0x3e5f, 0x3e63, 0x3e67, 0x3e6b, 0x3e6f, 0x3e72, 0x3e76, 0x3e7a,
    0x3e7d, 0x3e81, 0x3e84, 0x3e88, 0x3e8b, 0x3e8e, 0x3e92, 0x3e95, 0x3e98,
    0x3e9b, 0x3e9e, 0x3ea1, 0x3ea4, 0x3ea7, 0x3eaa, 0x3eac, 0x3eaf, 0x3eb2,
    0x3eb4, 0x3eb7, 0x3eba, 0x0000};
}
int bFixATan(int argument) {
    const bool negative = argument < 0;
    const unsigned magnitudeWord = negative ? 0u - std::bit_cast<unsigned>(argument) : unsigned(argument);
    // INT_MIN has no representable positive magnitude in the original word.
    // It takes the same signed branch and signed table-index arithmetic.
    const int magnitude = std::bit_cast<int>(magnitudeWord);
    unsigned low, high, fraction;
    if (magnitude >= 0x200000) {
        if (magnitude < 0x1000000) { low = 0x3eba; high = 0x3fd7; fraction = magnitudeWord >> 8; }
        else { low = high = 0x3fff; fraction = 0; }
    } else {
        const bool upper = magnitude >= 0x40000;
        const auto* table = upper ? fixedAtanHigh : fixedAtanLow;
        const int index = magnitude >> (upper ? 14 : 11);
        low = table[index]; high = table[index + 1];
        fraction = upper ? (magnitudeWord & 0x3fffu) << 2 : (magnitudeWord & 0x7ffu) << 5;
    }
    const unsigned product = (high - low) * fraction;
    const unsigned blended = low + unsigned(std::bit_cast<int>(product) >> 16);
    return std::bit_cast<int>(negative ? 0u - blended : blended);
}
int ArcSine_45dd10(float sine) {
    return WithPrecision([&]<class Real>() -> int {
        const bool negative = sine < 0.0f;
        if (negative) sine = -sine;
        if (sine >= 1.0f) return negative ? 0xc000 : 0x4000;
        const int fixed = IntegerConversion::ToInt32(Real(sine) * 65536.0);
        int span = 0x8000;
        int level = 0;
        int start = span;
        if (fixed >= start) {
            while (level < 11 && fixed >= start) { span >>= 1; start += span; ++level; }
        }
        start -= span;
        const int piece = (fixed - start) >> (11 - level);
        const int base = start + (span >> 4) * piece;
        const auto& sample = kArcSineSamples[level * 16 + piece];
        const Real delta = Real(sine) - Real(base) * 0x1p-16;
        const int offset = IntegerConversion::ToInt32(delta * sample.slope * -65536.0);
        const unsigned low = unsigned(static_cast<unsigned short>(sample.angle - offset));
        // i686 preserves the second truncation's upper word on the positive path.
        return std::bit_cast<int>(negative ? 0x10000u - low : (unsigned(offset) & 0xffff0000u) | low);
    });
}
}

#else
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/math/scalar/fixedangle.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::math {

namespace {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
struct ArcSineSample {
    unsigned short angle;
    unsigned short padding;
    float slope;
};
static_assert(sizeof(ArcSineSample) == 8);
static_assert(offsetof(ArcSineSample, slope) == 4);

// Preserve the original float bits, including the stored endpoint.
constexpr ArcSineSample kArcSineSamples[] = {
    {0x0000, 0, __builtin_bit_cast(float, 0x3e230553u)},
    {0x0146, 0, __builtin_bit_cast(float, 0x3e231f8au)},
    {0x028c, 0, __builtin_bit_cast(float, 0x3e236e2fu)},
    {0x03d3, 0, __builtin_bit_cast(float, 0x3e23f141u)},
    {0x051b, 0, __builtin_bit_cast(float, 0x3e24a8c1u)},
    {0x0664, 0, __builtin_bit_cast(float, 0x3e257a78u)},
    {0x07af, 0, __builtin_bit_cast(float, 0x3e266666u)},
    {0x08fc, 0, __builtin_bit_cast(float, 0x3e27a0f9u)},
    {0x0a4b, 0, __builtin_bit_cast(float, 0x3e290ff9u)},
    {0x0b9d, 0, __builtin_bit_cast(float, 0x3e2ab368u)},
    {0x0cf3, 0, __builtin_bit_cast(float, 0x3e2c8b44u)},
    {0x0e4c, 0, __builtin_bit_cast(float, 0x3e2e978du)},
    {0x0fa9, 0, __builtin_bit_cast(float, 0x3e310cb3u)},
    {0x110b, 0, __builtin_bit_cast(float, 0x3e33d07du)},
    {0x1273, 0, __builtin_bit_cast(float, 0x3e36c8b4u)},
    {0x13e0, 0, __builtin_bit_cast(float, 0x3e3a43feu)},
    {0x1555, 0, __builtin_bit_cast(float, 0x3e3d3c36u)},
    {0x1612, 0, __builtin_bit_cast(float, 0x3e3f4880u)},
    {0x16d1, 0, __builtin_bit_cast(float, 0x3e418937u)},
    {0x1793, 0, __builtin_bit_cast(float, 0x3e43e426u)},
    {0x1857, 0, __builtin_bit_cast(float, 0x3e467382u)},
    {0x191d, 0, __builtin_bit_cast(float, 0x3e491d15u)},
    {0x19e6, 0, __builtin_bit_cast(float, 0x3e4bfb16u)},
    {0x1ab2, 0, __builtin_bit_cast(float, 0x3e4f27bbu)},
    {0x1b81, 0, __builtin_bit_cast(float, 0x3e5288ceu)},
    {0x1c54, 0, __builtin_bit_cast(float, 0x3e561e4fu)},
    {0x1d2a, 0, __builtin_bit_cast(float, 0x3e5a0275u)},
    {0x1e04, 0, __builtin_bit_cast(float, 0x3e5e353fu)},
    {0x1ee2, 0, __builtin_bit_cast(float, 0x3e62d0e5u)},
    {0x1fc5, 0, __builtin_bit_cast(float, 0x3e67bb30u)},
    {0x20ad, 0, __builtin_bit_cast(float, 0x3e6d288du)},
    {0x219a, 0, __builtin_bit_cast(float, 0x3e733333u)},
    {0x228d, 0, __builtin_bit_cast(float, 0x3e780347u)},
    {0x2309, 0, __builtin_bit_cast(float, 0x3e7b98c8u)},
    {0x2387, 0, __builtin_bit_cast(float, 0x3e7f2e49u)},
    {0x2407, 0, __builtin_bit_cast(float, 0x3e818937u)},
    {0x2488, 0, __builtin_bit_cast(float, 0x3e839581u)},
    {0x250c, 0, __builtin_bit_cast(float, 0x3e85bc02u)},
    {0x2591, 0, __builtin_bit_cast(float, 0x3e8809d5u)},
    {0x2619, 0, __builtin_bit_cast(float, 0x3e8a7efau)},
    {0x26a4, 0, __builtin_bit_cast(float, 0x3e8d1b71u)},
    {0x2731, 0, __builtin_bit_cast(float, 0x3e8fec57u)},
    {0x27c1, 0, __builtin_bit_cast(float, 0x3e92e48fu)},
    {0x2854, 0, __builtin_bit_cast(float, 0x3e961e4fu)},
    {0x28ea, 0, __builtin_bit_cast(float, 0x3e99999au)},
    {0x2984, 0, __builtin_bit_cast(float, 0x3e9d6388u)},
    {0x2a21, 0, __builtin_bit_cast(float, 0x3ea17c1cu)},
    {0x2ac2, 0, __builtin_bit_cast(float, 0x3ea5f06fu)},
    {0x2b68, 0, __builtin_bit_cast(float, 0x3ea9930cu)},
    {0x2bbd, 0, __builtin_bit_cast(float, 0x3eac2268u)},
    {0x2c13, 0, __builtin_bit_cast(float, 0x3eaed917u)},
    {0x2c6b, 0, __builtin_bit_cast(float, 0x3eb1b717u)},
    {0x2cc4, 0, __builtin_bit_cast(float, 0x3eb4bc6au)},
    {0x2d1e, 0, __builtin_bit_cast(float, 0x3eb7e910u)},
    {0x2d7a, 0, __builtin_bit_cast(float, 0x3ebb4a23u)},
    {0x2dd8, 0, __builtin_bit_cast(float, 0x3ebedfa4u)},
    {0x2e37, 0, __builtin_bit_cast(float, 0x3ec2b6aeu)},
    {0x2e98, 0, __builtin_bit_cast(float, 0x3ec6c227u)},
    {0x2efc, 0, __builtin_bit_cast(float, 0x3ecb295fu)},
    {0x2f61, 0, __builtin_bit_cast(float, 0x3ecfd220u)},
    {0x2fc9, 0, __builtin_bit_cast(float, 0x3ed4e3bdu)},
    {0x3034, 0, __builtin_bit_cast(float, 0x3eda511au)},
    {0x30a1, 0, __builtin_bit_cast(float, 0x3ee04189u)},
    {0x3111, 0, __builtin_bit_cast(float, 0x3ee6c227u)},
    {0x3184, 0, __builtin_bit_cast(float, 0x3eebfb16u)},
    {0x31bf, 0, __builtin_bit_cast(float, 0x3eefaaceu)},
    {0x31fb, 0, __builtin_bit_cast(float, 0x3ef39c0fu)},
    {0x3238, 0, __builtin_bit_cast(float, 0x3ef7b4a2u)},
    {0x3276, 0, __builtin_bit_cast(float, 0x3efc0ebfu)},
    {0x32b5, 0, __builtin_bit_cast(float, 0x3f004ea5u)},
    {0x32f5, 0, __builtin_bit_cast(float, 0x3f02bd3cu)},
    {0x3337, 0, __builtin_bit_cast(float, 0x3f055326u)},
    {0x3379, 0, __builtin_bit_cast(float, 0x3f0809d5u)},
    {0x33bd, 0, __builtin_bit_cast(float, 0x3f0afb7fu)},
    {0x3403, 0, __builtin_bit_cast(float, 0x3f0e1b09u)},
    {0x344a, 0, __builtin_bit_cast(float, 0x3f11758eu)},
    {0x3493, 0, __builtin_bit_cast(float, 0x3f15119du)},
    {0x34dd, 0, __builtin_bit_cast(float, 0x3f18f5c3u)},
    {0x352a, 0, __builtin_bit_cast(float, 0x3f1d2f1bu)},
    {0x3578, 0, __builtin_bit_cast(float, 0x3f21d14eu)},
    {0x35c9, 0, __builtin_bit_cast(float, 0x3f258e22u)},
    {0x35f2, 0, __builtin_bit_cast(float, 0x3f283127u)},
    {0x361d, 0, __builtin_bit_cast(float, 0x3f2afb7fu)},
    {0x3647, 0, __builtin_bit_cast(float, 0x3f2de69bu)},
    {0x3673, 0, __builtin_bit_cast(float, 0x3f30ff97u)},
    {0x369f, 0, __builtin_bit_cast(float, 0x3f344674u)},
    {0x36cc, 0, __builtin_bit_cast(float, 0x3f37bb30u)},
    {0x36fa, 0, __builtin_bit_cast(float, 0x3f3b645au)},
    {0x3729, 0, __builtin_bit_cast(float, 0x3f3f4880u)},
    {0x3759, 0, __builtin_bit_cast(float, 0x3f4374bcu)},
    {0x378a, 0, __builtin_bit_cast(float, 0x3f47e282u)},
    {0x37bb, 0, __builtin_bit_cast(float, 0x3f4cac08u)},
    {0x37ef, 0, __builtin_bit_cast(float, 0x3f51cac1u)},
    {0x3823, 0, __builtin_bit_cast(float, 0x3f5758e2u)},
    {0x3859, 0, __builtin_bit_cast(float, 0x3f5d5cfbu)},
    {0x3890, 0, __builtin_bit_cast(float, 0x3f63eab3u)},
    {0x38c9, 0, __builtin_bit_cast(float, 0x3f69374cu)},
    {0x38e6, 0, __builtin_bit_cast(float, 0x3f6cfaadu)},
    {0x3904, 0, __builtin_bit_cast(float, 0x3f70ebeeu)},
    {0x3922, 0, __builtin_bit_cast(float, 0x3f75182bu)},
    {0x3941, 0, __builtin_bit_cast(float, 0x3f7978d5u)},
    {0x3960, 0, __builtin_bit_cast(float, 0x3f7e1b09u)},
    {0x3980, 0, __builtin_bit_cast(float, 0x3f817f63u)},
    {0x39a0, 0, __builtin_bit_cast(float, 0x3f841bdau)},
    {0x39c1, 0, __builtin_bit_cast(float, 0x3f86dfa4u)},
    {0x39e3, 0, __builtin_bit_cast(float, 0x3f89d14eu)},
    {0x3a05, 0, __builtin_bit_cast(float, 0x3f8cf766u)},
    {0x3a29, 0, __builtin_bit_cast(float, 0x3f905879u)},
    {0x3a4d, 0, __builtin_bit_cast(float, 0x3f93fe5du)},
    {0x3a72, 0, __builtin_bit_cast(float, 0x3f97ec57u)},
    {0x3a98, 0, __builtin_bit_cast(float, 0x3f9c2f83u)},
    {0x3abf, 0, __builtin_bit_cast(float, 0x3fa0d4feu)},
    {0x3ae7, 0, __builtin_bit_cast(float, 0x3fa49518u)},
    {0x3afb, 0, __builtin_bit_cast(float, 0x3fa73eabu)},
    {0x3b10, 0, __builtin_bit_cast(float, 0x3faa0c4au)},
    {0x3b26, 0, __builtin_bit_cast(float, 0x3facfdf4u)},
    {0x3b3b, 0, __builtin_bit_cast(float, 0x3fb01a37u)},
    {0x3b51, 0, __builtin_bit_cast(float, 0x3fb3645au)},
    {0x3b68, 0, __builtin_bit_cast(float, 0x3fb6dc5du)},
    {0x3b7f, 0, __builtin_bit_cast(float, 0x3fba8c15u)},
    {0x3b96, 0, __builtin_bit_cast(float, 0x3fbe76c9u)},
    {0x3bae, 0, __builtin_bit_cast(float, 0x3fc2a305u)},
    {0x3bc6, 0, __builtin_bit_cast(float, 0x3fc71aa0u)},
    {0x3bdf, 0, __builtin_bit_cast(float, 0x3fcbe426u)},
    {0x3bf8, 0, __builtin_bit_cast(float, 0x3fd1096cu)},
    {0x3c12, 0, __builtin_bit_cast(float, 0x3fd69ad4u)},
    {0x3c2d, 0, __builtin_bit_cast(float, 0x3fdca234u)},
    {0x3c49, 0, __builtin_bit_cast(float, 0x3fe3367au)},
    {0x3c65, 0, __builtin_bit_cast(float, 0x3fe889a0u)},
    {0x3c74, 0, __builtin_bit_cast(float, 0x3fec4d01u)},
    {0x3c83, 0, __builtin_bit_cast(float, 0x3ff044d0u)},
    {0x3c92, 0, __builtin_bit_cast(float, 0x3ff4710du)},
    {0x3ca1, 0, __builtin_bit_cast(float, 0x3ff8d845u)},
    {0x3cb0, 0, __builtin_bit_cast(float, 0x3ffd7dbfu)},
    {0x3cc0, 0, __builtin_bit_cast(float, 0x40013405u)},
    {0x3cd0, 0, __builtin_bit_cast(float, 0x4003ced9u)},
    {0x3ce1, 0, __builtin_bit_cast(float, 0x40069446u)},
    {0x3cf2, 0, __builtin_bit_cast(float, 0x40098937u)},
    {0x3d03, 0, __builtin_bit_cast(float, 0x400cb0f2u)},
    {0x3d14, 0, __builtin_bit_cast(float, 0x4010154du)},
    {0x3d27, 0, __builtin_bit_cast(float, 0x4013b98cu)},
    {0x3d39, 0, __builtin_bit_cast(float, 0x4017a92au)},
    {0x3d4c, 0, __builtin_bit_cast(float, 0x401bedfau)},
    {0x3d5f, 0, __builtin_bit_cast(float, 0x40209518u)},
    {0x3d73, 0, __builtin_bit_cast(float, 0x40245879u)},
    {0x3d7e, 0, __builtin_bit_cast(float, 0x402703b0u)},
    {0x3d88, 0, __builtin_bit_cast(float, 0x4029d2f2u)},
    {0x3d93, 0, __builtin_bit_cast(float, 0x402cc63fu)},
    {0x3d9e, 0, __builtin_bit_cast(float, 0x402fe282u)},
    {0x3da9, 0, __builtin_bit_cast(float, 0x40332b02u)},
    {0x3db4, 0, __builtin_bit_cast(float, 0x4036a64cu)},
    {0x3dbf, 0, __builtin_bit_cast(float, 0x403a5604u)},
    {0x3dcb, 0, __builtin_bit_cast(float, 0x403e425bu)},
    {0x3dd7, 0, __builtin_bit_cast(float, 0x4042703bu)},
    {0x3de3, 0, __builtin_bit_cast(float, 0x4046e7d5u)},
    {0x3def, 0, __builtin_bit_cast(float, 0x404bb2ffu)},
    {0x3dfc, 0, __builtin_bit_cast(float, 0x4050d9e8u)},
    {0x3e09, 0, __builtin_bit_cast(float, 0x40566cf4u)},
    {0x3e17, 0, __builtin_bit_cast(float, 0x405c75f7u)},
    {0x3e24, 0, __builtin_bit_cast(float, 0x40630be1u)},
    {0x3e33, 0, __builtin_bit_cast(float, 0x40685d64u)},
    {0x3e3a, 0, __builtin_bit_cast(float, 0x406c240bu)},
    {0x3e41, 0, __builtin_bit_cast(float, 0x40701bdau)},
    {0x3e49, 0, __builtin_bit_cast(float, 0x407449bau)},
    {0x3e50, 0, __builtin_bit_cast(float, 0x4078af4fu)},
    {0x3e58, 0, __builtin_bit_cast(float, 0x407d54cau)},
    {0x3e60, 0, __builtin_bit_cast(float, 0x4081205cu)},
    {0x3e68, 0, __builtin_bit_cast(float, 0x4083bc02u)},
    {0x3e70, 0, __builtin_bit_cast(float, 0x40868241u)},
    {0x3e79, 0, __builtin_bit_cast(float, 0x40897732u)},
    {0x3e81, 0, __builtin_bit_cast(float, 0x408c9fbeu)},
    {0x3e8a, 0, __builtin_bit_cast(float, 0x40900347u)},
    {0x3e93, 0, __builtin_bit_cast(float, 0x4093a92au)},
    {0x3e9c, 0, __builtin_bit_cast(float, 0x409798c8u)},
    {0x3ea6, 0, __builtin_bit_cast(float, 0x409bde6au)},
    {0x3eb0, 0, __builtin_bit_cast(float, 0x40a08659u)},
    {0x3eba, 0, __builtin_bit_cast(float, 0x40a449bau)},
    {0x3ebf, 0, __builtin_bit_cast(float, 0x40a6f5c3u)},
    {0x3ec4, 0, __builtin_bit_cast(float, 0x40a9c433u)},
    {0x3ec9, 0, __builtin_bit_cast(float, 0x40acb780u)},
    {0x3ecf, 0, __builtin_bit_cast(float, 0x40afd495u)},
    {0x3ed4, 0, __builtin_bit_cast(float, 0x40b31de7u)},
    {0x3eda, 0, __builtin_bit_cast(float, 0x40b6985fu)},
    {0x3edf, 0, __builtin_bit_cast(float, 0x40ba48e9u)},
    {0x3ee5, 0, __builtin_bit_cast(float, 0x40be346eu)},
    {0x3eeb, 0, __builtin_bit_cast(float, 0x40c26320u)},
    {0x3ef1, 0, __builtin_bit_cast(float, 0x40c6db8cu)},
    {0x3ef7, 0, __builtin_bit_cast(float, 0x40cba6b5u)},
    {0x3efe, 0, __builtin_bit_cast(float, 0x40d0ce70u)},
    {0x3f04, 0, __builtin_bit_cast(float, 0x40d660aau)},
    {0x3f0b, 0, __builtin_bit_cast(float, 0x40dc6b51u)},
    {0x3f12, 0, __builtin_bit_cast(float, 0x40e30069u)},
    {0x3f19, 0, __builtin_bit_cast(float, 0x40ea36e3u)},
    {0x3f20, 0, __builtin_bit_cast(float, 0x40f22824u)},
    {0x3f28, 0, __builtin_bit_cast(float, 0x40faf909u)},
    {0x3f30, 0, __builtin_bit_cast(float, 0x41026944u)},
    {0x3f38, 0, __builtin_bit_cast(float, 0x4107f7cfu)},
    {0x3f40, 0, __builtin_bit_cast(float, 0x410e4d6au)},
    {0x3f49, 0, __builtin_bit_cast(float, 0x41159ce0u)},
    {0x3f53, 0, __builtin_bit_cast(float, 0x411e2eb2u)},
    {0x3f5d, 0, __builtin_bit_cast(float, 0x41286ae8u)},
    {0x3f67, 0, __builtin_bit_cast(float, 0x4134f141u)},
    {0x3f72, 0, __builtin_bit_cast(float, 0x4144c361u)},
    {0x3f7f, 0, __builtin_bit_cast(float, 0x4159a3d7u)},
    {0x3f8c, 0, __builtin_bit_cast(float, 0x41770831u)},
    {0x3f9c, 0, __builtin_bit_cast(float, 0x41928312u)},
    {0x3fae, 0, __builtin_bit_cast(float, 0x41bef007u)},
    {0x3fc6, 0, __builtin_bit_cast(float, 0x42667b30u)},
    {0x3fff, 0, __builtin_bit_cast(float, 0xb99d4952u)},
};
static_assert(sizeof(kArcSineSamples) == 0x688);
#endif

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}


}  // namespace

// 0x0045E030. A curve read out of a table of sixteen-bit samples, odd in
// magnitude: the sign is taken off the argument first and put back on the
// answer last, so only the size of the argument is ever looked up.
//
// Two tables cover the argument between them and the step between samples
// differs, which is why the shift and the mask differ with them: below 0x40000
// the table at 0x008ED180 is stepped every 0x800, and up to 0x200000 the one
// at 0x008ED288 every 0x4000. In both cases what is left of the argument is
// scaled to a sixteen-bit fraction between the sample and the one after it,
// and the two are blended with a multiply and a shift back down.
//
// Above 0x200000 there is no table. The last stretch is one straight line
// between two constants, and past 0x01000000 the answer is the flat 0x3FFF.
int bFixATan(int argument) {
    const unsigned negative = argument < 0;
    const unsigned magnitudeWord = negative
        ? 0u - __builtin_bit_cast(unsigned, argument)
        : __builtin_bit_cast(unsigned, argument);
    const int magnitude = __builtin_bit_cast(int, magnitudeWord);
    unsigned low;
    unsigned high;
    unsigned fraction;

    if (magnitude >= 0x200000) {
        if (magnitude < 0x1000000) {
            low = 0x3eba;
            high = 0x3fd7;
            fraction = magnitudeWord >> 8;
        } else {
            low = high = 0x3fff;
            fraction = 0;
        }
    } else {
        // Each index advances by one WORD, not a pair of samples. Integer
        // address arithmetic also retains the original wrapping NEG/LEA.
        const bool upper = magnitude >= 0x40000;
        const unsigned base = upper ? NFS_AT_INT(data_008ED288)
            : NFS_AT_INT(data_008ECD78, 0x408);
        const unsigned index = __builtin_bit_cast(unsigned,
            magnitude >> (upper ? 14 : 11));
        const unsigned short* const sample =
            reinterpret_cast<const unsigned short*>(base + index * 2u);
        asm volatile("movzwl (%[sample]), %%ecx\n\t"
                     "movzwl 2(%[sample]), %%eax"
                     : "=&c"(low), "=&a"(high)
                     : [sample] "r"(sample)
                     : "memory");
        fraction = upper ? (magnitudeWord & 0x3fffu) << 2
                         : (magnitudeWord & 0x7ffu) << 5;
    }

    // IMUL keeps the low DWORD, then SAR sign-extends that wrapped word.
    // Preserve the original ECX sample and EDX fraction at the return edge.
    asm volatile("subl %%ecx, %%eax\n\t"
                 "imull %%edx, %%eax\n\t"
                 "sarl $0x10, %%eax\n\t"
                 "addl %%ecx, %%eax\n\t"
                 "testl %[negative], %[negative]\n\t"
                 "jz 1f\n\t"
                 "negl %%eax\n\t"
                 "1:"
                 : "+&a"(high), "+c"(low), "+d"(fraction)
                 : [negative] "r"(negative)
                 : "cc", "memory");
    return __builtin_bit_cast(int, high);
}
// 0x0045DD10. Arc sine, answered as a binary angle: a whole turn is 0x10000,
// so a right angle is 0x4000. The answer is the whole of eax, because the
// callers read it whole (`sub ecx,eax` at 0x004623C5, `mov [esp+0x1c],eax` at
// 0x00462956): a right angle is 0x4000 or 0xC000, the negative tail is
// 0x10000 less the angle, and the positive tail writes only `mov ax,cx`, so
// the high half of the second truncation is left above the angle.
//
// The sign is taken off first and put back at the end, and a sine at or past
// one answers a right angle without looking anything up. What is left is a
// table lookup over an argument that is not evenly divided: the search halves
// the interval up to eleven times, so the pieces crowd towards one where the
// curve turns steepest. The level and the sixteenth within it index a table of
// eight byte entries at 0x008EC4E8 -- an angle in the first word, the slope
// over that piece in the float behind it -- and the answer is the entry's
// angle less the slope times how far into the piece the argument fell.
//
// The comparisons are spelled so that a sine which is not a number falls where
// the original leaves it: `ah & 0x05` even, tested by parity, is greater *or*
// unordered, so neither the negation nor the right angle happens for one.
int ArcSine_45dd10(float sine) {
    unsigned answer;
    // Keep the original one-slot x87 pipeline, true argument publication,
    // raw _ftol ST0 inputs and partial-register reply. The private words hold
    // an integer start, the argument address and entry ECX, respectively.
    // Original normal-path start overwrites its saved ECX word: only the
    // fast path restores entry ECX; the normal path returns start in ECX.
    asm volatile(
        "leal %[sine], %%eax\n\t"
        "pushl %%ecx\n\t"
        "pushl %%eax\n\t"
        "leal -4(%%esp), %%esp\n\t"
        "flds (%%eax)\n\t"
        "fcomps %[zero]\n\t"
        "xorl %%ebx, %%ebx\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 1f\n\t"
        "movl 4(%%esp), %%eax\n\t"
        "flds (%%eax)\n\t"
        "movl $1, %%ebx\n\t"
        "fchs\n\t"
        "fstps (%%eax)\n"
        "1:\n\t"
        "movl 4(%%esp), %%eax\n\t"
        "flds (%%eax)\n\t"
        "fcomps %[one]\n\t"
        "fnstsw %%ax\n\t"
        "testb $1, %%ah\n\t"
        "jne 2f\n\t"
        "movl %%ebx, %%eax\n\t"
        "negl %%eax\n\t"
        "sbbl %%eax, %%eax\n\t"
        "andl $0x8000, %%eax\n\t"
        "addl $0x4000, %%eax\n\t"
        "jmp 7f\n"
        "2:\n\t"
        "movl 4(%%esp), %%eax\n\t"
        "flds (%%eax)\n\t"
        "fmuls %[inputScale]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "movl $0x8000, %%edx\n\t"
        "xorl %%esi, %%esi\n\t"
        "cmpl %%edx, %%eax\n\t"
        "movl %%edx, %%ecx\n\t"
        "jl 4f\n"
        "3:\n\t"
        "cmpl $0xb, %%esi\n\t"
        "jge 4f\n\t"
        "sarl $1, %%edx\n\t"
        "addl %%edx, %%ecx\n\t"
        "incl %%esi\n\t"
        "cmpl %%ecx, %%eax\n\t"
        "jge 3b\n"
        "4:\n\t"
        "subl %%edx, %%ecx\n\t"
        "movl %%ecx, %%edi\n\t"
        "movl $0xb, %%ecx\n\t"
        "subl %%esi, %%ecx\n\t"
        "subl %%edi, %%eax\n\t"
        "sarl %%cl, %%eax\n\t"
        "sarl $4, %%edx\n\t"
        "shll $4, %%esi\n\t"
        "imull %%eax, %%edx\n\t"
        "addl %%edi, %%edx\n\t"
        "movl %%edx, (%%esp)\n\t"
        "addl %%eax, %%esi\n\t"
        "shll $3, %%esi\n\t"
        "fildl (%%esp)\n\t"
        "fmuls %[startScale]\n\t"
        "movl 4(%%esp), %%eax\n\t"
        "fsubrs (%%eax)\n\t"
        "fmuls %c[slope](%%esi)\n\t"
        "fmuls %[outputScale]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "xorl %%ecx, %%ecx\n\t"
        "movw %c[angle](%%esi), %%cx\n\t"
        "subw %%ax, %%cx\n\t"
        "testl %%ebx, %%ebx\n\t"
        "je 5f\n\t"
        "movl $0x10000, %%eax\n\t"
        "subl %%ecx, %%eax\n\t"
        "jmp 6f\n"
        "5:\n\t"
        "movw %%cx, %%ax\n"
        "6:\n\t"
        "movl (%%esp), %%ecx\n\t"
        "jmp 8f\n"
        "7:\n\t"
        "movl 8(%%esp), %%ecx\n"
        "8:\n\t"
        "leal 12(%%esp), %%esp"
        : "=&a"(answer), [sine] "+m"(sine)
        : [zero] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedFloatZero))),
          [one] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedUnitAndBaseInterface))),
          [inputScale] "m"(*reinterpret_cast<const float*>(::nfs::math::FixedPoint16ScaleAddress())),
          [startScale] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedFixed16Unit))),
          [outputScale] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(rdata_00894230))),
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
          [slope] "i"(&kArcSineSamples[0].slope),
          [angle] "i"(&kArcSineSamples[0].angle)
#else
          [slope] "i"(0x008ec4ecu), [angle] "i"(0x008ec4e8u)
#endif
        : "ebx", "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return __builtin_bit_cast(int, answer);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045dd10, nfs::math::ArcSine_45dd10);
NFS_DIAGNOSTIC_CODE(0x0045dd10, nfs::math::ArcSine_45dd10);
NFS_BIND_CODE(0x0045e030, nfs::math::bFixATan);
NFS_DIAGNOSTIC_CODE(0x0045e030, nfs::math::bFixATan);

#endif
