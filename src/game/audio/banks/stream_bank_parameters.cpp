#include "game/audio/banks/stream_bank_detail.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::audio {
int PitchMultiplier_4ea620(unsigned);
int NFS_THISCALL Guarded_83179c(void*, void*);
using namespace streamdetail;
namespace {
int HighHalf(StreamBank* self, unsigned offset) {
    void* const packed = At<void*>(self, 0x10);
    return packed == nullptr ? 0 : (At<unsigned>(packed, offset) >> 16) & 0x7fff;
}
int GatedLowHalf(StreamBank* self) {
    void* const packed = At<void*>(self, 0x10);
    if (packed == nullptr) return 0;
    void* const world = Global<void* volatile>(NFS_AT(bss_00911FA8));
    void* const owner = At<void*>(world, 0x24);
    const unsigned enabled = At<unsigned>(owner, 0x24);
    // Both native branches read the packed word even when the gate is zero.
    const unsigned word = At<unsigned>(packed);
    return enabled == 0 ? 0 : word & 0xffff;
}
void Publish(void* node) {
    void* const handle = At<void*>(node);
    if (handle != nullptr) Guarded_83179c(handle, Field(node, 4));
}

// Native FILD(local), hold table, FMUL, FSTP32(self+3C), slot40. The table
// read precedes the rounded publication; it must not move after that store.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ScalePitchAndRefresh(StreamBank* self, int cents) {
    const auto& factor = Global<const volatile float>(NFS_AT(rdata_00897670));
    asm volatile(
        "fildl %[cents]\n\t"
        "mov %[self],%%ecx\n\tmov (%%ecx),%%edx\n\t"
        "fmuls %[factor]\n\tfstps 0x3c(%%ecx)\n\t"
        "call *0x40(%%edx)"
        : : [self] "m"(self), [cents] "m"(cents), [factor] "m"(factor)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}

void StreamBank::PublishReverb(void* firstNode) {
    const int scale = HighHalf(this, 0);
    void* const settingsAtStart = At<void*>(this, 0x40);
    const int roomLevel = At<int>(settingsAtStart, 0x38);
    void* const roomAtStart = At<void*>(this, 0x44);
    const int shaped = Subtract(MultiplyShift15(MultiplyShift15(roomLevel, scale),
                                               0x7fff), 0x7fff);
    // Native holds these two values across every conversion/source callback.
    const int reflection = At<int>(roomAtStart, 0xd0);
    const int reverb = MultiplyShift15(At<int>(roomAtStart, 0xcc), scale);
    At<int>(firstNode, 0x14) = Clamp(shaped, -0x7fff, 0);
    At<int>(At<void*>(this, 0x28), 0x18) = Clamp(shaped, -0x7fff, 0);

    void* const settingsNow = At<void*>(this, 0x40);
    const int obstruction = MultiplyShift15(At<int>(settingsNow, 0x74), scale);
    At<int>(At<void*>(this, 0x28), 0x68) = Clamp(obstruction, 0, 0x7fff);

    int value = math::IntegerConversion::ToInt32(FloatAt(this, 0x84));
    At<int>(At<void*>(this, 0x28), 8) = Clamp(value, 0, 0x2710);
    value = math::IntegerConversion::ToInt32(
        static_cast<long double>(FloatAt(this, 0x3c)) *
        Constant(NFS_AT(rdata_008991A0)));
    At<int>(At<void*>(this, 0x28), 0x44) =
        Clamp(Subtract(-0x3fff, value), -0x3fff, 0x3fff);

    void* const sourceNow = At<void*>(this, 0x38);
    using Delay = long double NFS_THISCALL(void*);
    const long double delay = reinterpret_cast<Delay*>(
        At<unsigned>(reinterpret_cast<void*>(Table(sourceNow)), 0x4c))(sourceNow);
    value = math::IntegerConversion::ToInt32(delay * Constant(NFS_AT(rdata_0089913C)));
    At<int>(At<void*>(this, 0x28), 0x10) = Clamp(value, 0, 0x400);

    value = At<int>(At<void*>(this, 0x38), 0x12c);
    At<int>(At<void*>(this, 0x28), 0x48) = Clamp(value, 0, 0x400);
    value = GatedLowHalf(this);
    At<int>(At<void*>(this, 0x28), 0x40) = Clamp(value, 0, 0x10000);
    At<int>(At<void*>(this, 0x28), 0x38) =
        Clamp(Subtract(reflection, 0x7fff), -0x7fff, 0);
    At<int>(At<void*>(this, 0x28), 0x3c) = Clamp(reverb, 0, 0x7fff);

    int reading = HighHalf(this, 8);
    const int ceiling = At<int>(At<void*>(this, 0x38), 0x134);
    if (ceiling < reading) reading = ceiling;
    At<int>(At<void*>(this, 0x28), 0x58) = Clamp(reading, 0, 0x61a8);
    const unsigned char enabled = At<unsigned char>(At<void*>(this, 0x40), 0x80);
    At<int>(At<void*>(this, 0x28), 0x5c) = enabled != 0 ? 0x2af8 : 0;
    At<int>(At<void*>(this, 0x28), 0x64) = 0;
    Publish(At<void*>(this, 0x28));
}

void StreamBank::PublishSource(void* firstNode) {
    void* const body = At<void*>(At<void*>(this, 0x14), 0x34);
    int value = math::IntegerConversion::ToInt32(
        static_cast<long double>(FloatAt(body, 0xa4)) *
        Constant(NFS_AT(rdata_00897DEC)));
    // This first destination is held before the conversion, unlike later ones.
    At<int>(firstNode, 8) = Clamp(value, 0, 0x2710);
    value = HighHalf(this, 4);
    At<int>(At<void*>(this, 0x30), 0x0c) = Clamp(value, 0, 0x8013);
    value = GatedLowHalf(this);
    At<int>(At<void*>(this, 0x30), 0x10) = Clamp(value, 0, 0x10000);

    void* const packedNow = At<void*>(this, 0x10);
    value = packedNow == nullptr ? 0 :
        PitchMultiplier_4ea620(At<unsigned>(packedNow, 8) & 0xffffu);
    At<int>(At<void*>(this, 0x30), 0x14) = Clamp(value, -0x3fff, 0x3fff);
    value = HighHalf(this, 8);
    At<int>(At<void*>(this, 0x30), 0x18) = Clamp(value, 0, 0x61a8);
    value = At<int>(At<void*>(this, 0x44), 0xcc);
    At<int>(At<void*>(this, 0x30), 0x1c) = Clamp(value, 0, 0x7fff);
    value = At<int>(At<void*>(this, 0x44), 0xd0);
    At<int>(At<void*>(this, 0x30), 0x20) = Clamp(value, 0, 0x7fff);
    void* const modeNow = At<void*>(this, 0x48);
    const bool enabled = modeNow != nullptr && At<int>(modeNow, 0x38) != 0;
    At<int>(At<void*>(this, 0x30), 0x24) = enabled ? 1 : 0;
    Publish(At<void*>(this, 0x30));
}

void StreamBank::PublishParameters() {
    if (At<unsigned char>(this, 8) == 0) return;
    const unsigned decay = At<unsigned>(At<void*>(this, 0x40), 0xb8);
    // Native captures the packed pointer before publishing decay at +84.
    void* const packed = At<void*>(this, 0x10);
    At<unsigned>(this, 0x84) = decay;
    const int cents = packed == nullptr ? 0 :
        PitchMultiplier_4ea620(At<unsigned>(packed, 8) & 0xffffu);
    ScalePitchAndRefresh(this, cents);
    void* const firstReverb = At<void*>(this, 0x28);
    if (firstReverb != nullptr) PublishReverb(firstReverb);
    void* const firstSource = At<void*>(this, 0x30);
    if (firstSource != nullptr) PublishSource(firstSource);
}
}
