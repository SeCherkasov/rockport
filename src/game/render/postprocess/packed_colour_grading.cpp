#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/render/postprocess/colour_grading_tables.h"
#include "game/math/vectors/yiq_rgb_coefficients.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::render {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}
namespace {

// The pair of clamps every one of the four results of 0x006E7750 goes
// through.  Transcribed by the flag bits: `test ah,0x41; jne' falls through
// only when st0 is strictly greater, and `test ah,0x05; jp' falls through
// only when st0 is strictly less and the comparison is ordered.  A value
// comparing unordered therefore takes neither clamp, which is what the two
// C++ comparisons below do as well.
float ClampToUnit(float value) {
    if (value > NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {          // 1.0f
        value = static_cast<float>(NFS_OBJ(sharedDoubleOne));   // 1.0
    }
    if (value < NFS_OBJ(sharedFloatZero)) {          // 0.0f
        value = static_cast<float>(NFS_OBJ(sharedDoubleZero));   // 0.0
    }
    return value;
}

}  // namespace

// 0x006E7750 (529 bytes, cdecl, one packed colour, answer in eax).
//
// Contrast and saturation in YIQ.  The three low bytes of the argument are
// red, green and blue; the top byte is carried through untouched.  The
// constants at 0x008B0100..0x008B0188 are the two halves of the YIQ matrix
// and the two contrast terms, and they are read from the image rather than
// written out here: 0.299/0.587/0.114 for Y, 0.596/-0.275/-0.321 for I,
// 0.212/-0.523/0.311 for Q, then 0.956/0.621, -0.272/-0.647 and
// -1.105/1.702 back, with luma scaled by 1.1081 and shifted by -0.075 and
// both chroma channels scaled by 1.115.
//
// The original keeps Y, I and Q on the x87 stack and spills only the three
// results as 32-bit floats; the spills are the local floats below.  The
// truncation at the end is `_ftol' (0x007C4B80), which rounds towards zero.
unsigned ColourGradingTables::AdjustPackedColour(unsigned colour) {
    const float scale = NFS_OBJ(sharedUnsignedByteNormalizationScale);          // 1/255
    const float red = static_cast<float>(static_cast<int>(colour & 0xffu)) * scale;
    const float green =
        static_cast<float>(static_cast<int>((static_cast<int>(colour) >> 8) & 0xff)) * scale;
    const float blue =
        static_cast<float>(static_cast<int>((static_cast<int>(colour) >> 16) & 0xff)) * scale;

    // I and Q.
    const float chromaI = static_cast<float>(
        red * NFS_OBJ(rdata_008B0128) - green * NFS_OBJ(rdata_008B0120) -
        blue * NFS_OBJ(rdata_008B0118));
    const float chromaQ = static_cast<float>(
        red * NFS_OBJ(rdata_008B0110) - green * NFS_OBJ(rdata_008B0108) +
        blue * NFS_OBJ(rdata_008B0100));

    // Y, with contrast applied, then clamped.
    double luma = red * NFS_OBJ(rdata_008B0138) +
                  green * NFS_OBJ(rdata_008B0140) +
                  blue * NFS_OBJ(rdata_008B0130);
    luma = luma * NFS_OBJ(rdata_008B0188, .field_00) - NFS_OBJ(rdata_008B0180);
    if (luma > NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
        luma = NFS_OBJ(sharedDoubleOne);
    }
    if (luma < NFS_OBJ(sharedFloatZero)) {
        luma = NFS_OBJ(sharedDoubleZero);
    }

    const double boostedI = chromaI * NFS_OBJ(rdata_008B0178);
    const double boostedQ = chromaQ * NFS_OBJ(rdata_008B0178);

    const auto& coefficients = math::yiqToRgbCoefficients;
    const float outRed = static_cast<float>(
        boostedI * coefficients.redI + boostedQ * coefficients.redQ + luma);
    const float outGreen = static_cast<float>(
        (luma - boostedI * coefficients.greenI) - boostedQ * coefficients.greenQ);
    const float outBlue = static_cast<float>(
        (luma - boostedI * coefficients.blueI) + boostedQ * coefficients.blueQ);

    const float back = NFS_OBJ(sharedUnsignedByteMaximum);           // 255
    // The original converts blue first, then green, then red, shifting the
    // accumulator left by eight between them.
    unsigned packed =
        static_cast<unsigned>(static_cast<int>(
            static_cast<long long>(ClampToUnit(outBlue) * back)));
    packed <<= 8;
    packed |= static_cast<unsigned>(static_cast<int>(
        static_cast<long long>(ClampToUnit(outGreen) * back)));
    packed <<= 8;
    packed |= static_cast<unsigned>(static_cast<int>(
        static_cast<long long>(ClampToUnit(outRed) * back)));
    return packed | (colour & 0xff000000u);
}

}  // namespace nfs::render
namespace nfs::sweep29 {
unsigned AdjustColourContrast_6e7750(unsigned colour) {
    return render::ColourGradingTables::AdjustPackedColour(colour);
}
}
NFS_BIND_CODE(0x006e7750, nfs::sweep29::AdjustColourContrast_6e7750);
NFS_DIAGNOSTIC_CODE(0x006e7750, nfs::sweep29::AdjustColourContrast_6e7750);
