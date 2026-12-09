#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/postprocess/colour_grading_tables.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::math {
long double EaseWithPivot(float value, float strength);
}

namespace nfs::render {

constinit const volatile float ColourGradingTables::rampBend_ = std::bit_cast<float>(0x3ee66666u);

struct ColourGradingTables::Workspace {
    // Native local-frame offsets, relative to its saved-register prefix.
    // Lock receives Pitch, so retained lock pointers also see these reused
    // cells. Sample holds row/span/third result and later the ramp index;
    // Coordinate holds column/across/along/second result. Do not split them.
    enum Slot : unsigned {
        Sample = 0x10,
        Coordinate = 0x14,
        RowCoordinate = 0x18,
        FirstResponse = 0x1c,
        SquarePixels = 0x20,
        Pitch = 0x24,
        Bits = 0x28
    };
    alignas(4) unsigned char storage[0x2c];

    template <class T>
    volatile T& Cell(Slot slot) {
        typedef T Aliased __attribute__((may_alias));
        return *reinterpret_cast<volatile Aliased*>(storage + slot);
    }

    void* LockResult() { return storage + Pitch; }

    void StoreFloat(Slot slot, long double value) {
        // These four-byte stores, including the first three Ease results,
        // are the native x87 rounding boundaries.
        asm volatile("fstps %0" : "=m"(Cell<float>(slot)) : "t"(value)
                     : "st", "memory");
    }
};

namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

float Zero() { return Global<float>(NFS_AT(sharedFloatZero)); }
float One() { return Global<float>(NFS_AT(sharedUnitAndBaseInterface)); }
float Full() { return Global<float>(NFS_AT(sharedUnsignedByteMaximum)); }

unsigned LowByte(int value) { return static_cast<unsigned>(value) & 0xffu; }

unsigned ResponseByte(long double value) {
    return LowByte(::nfs::math::IntegerConversion::ToInt32(value * Full()));
}

void StorePixel(void* pixels, unsigned index, unsigned value) {
    Global<unsigned>(reinterpret_cast<unsigned>(pixels) + index * 4u) = value;
}

long double EaseWords(unsigned value, unsigned strength) {
    long double result;
    // 6C35DC..6C363A passes raw binary32 words. A float argument copy could
    // otherwise quiet an sNaN before the proven EaseWithPivot boundary.
    asm volatile("push %[strength]\n\tpush %[value]\n\tcall %P[target]\n\t"
                 "lea 8(%%esp),%%esp"
                 : "=t"(result)
                 : [value] "r"(value), [strength] "r"(strength),
                   [target] "i"(&::nfs::math::EaseWithPivot)
                 : "eax", "ecx", "edx", "cc", "memory", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

}  // namespace

void ColourGradingTables::Rebuild() {
    Workspace work;
    BuildSquare(work);
    void* const ramp = PublishSquareCache();
    BuildRamp(work, ramp);
    PublishRampCache();
}

unsigned ColourGradingTables::SampleSquare(Workspace& work) {
    const int size = Global<int>(NFS_AT(data_008F9AF0));
    const unsigned firstStrength = Global<unsigned>(NFS_AT(data_008F94B0));
    work.StoreFloat(Workspace::Sample, static_cast<long double>(size) - One());
    const long double column = work.Cell<int>(Workspace::Coordinate);
    const float span = work.Cell<float>(Workspace::Sample);
    work.StoreFloat(Workspace::Coordinate, column / span);
    const unsigned across = work.Cell<unsigned>(Workspace::Coordinate);
    work.StoreFloat(Workspace::FirstResponse, EaseWords(across, firstStrength));

    const long double row = work.Cell<float>(Workspace::RowCoordinate);
    const unsigned secondStrength = Global<unsigned>(NFS_AT(data_008F94B4));
    work.StoreFloat(Workspace::Coordinate,
        row / work.Cell<float>(Workspace::Sample));
    const unsigned along = work.Cell<unsigned>(Workspace::Coordinate);
    work.StoreFloat(Workspace::Coordinate, EaseWords(along, secondStrength));

    const unsigned thirdStrength = Global<unsigned>(NFS_AT(data_008F94B8));
    work.StoreFloat(Workspace::Sample, EaseWords(across, thirdStrength));
    const unsigned fourthStrength = Global<unsigned>(NFS_AT(data_008F94BC));
    // Unlike the first three responses, the fourth reaches conversion wide.
    const long double fourth = EaseWords(along, fourthStrength);
    const unsigned top = ResponseByte(fourth);
    const unsigned first = ResponseByte(work.Cell<float>(Workspace::FirstResponse));
    const unsigned second = ResponseByte(work.Cell<float>(Workspace::Coordinate));
    const unsigned third = ResponseByte(work.Cell<float>(Workspace::Sample));
    return (top << 24) | (first << 16) | (second << 8) | third;
}

void ColourGradingTables::BuildSquare(Workspace& work) {
    void* const texture = Global<void*>(NFS_AT(bss_0098298C));
    ::nfs::platform::render::MapTexture(texture, 0, work.LockResult(), ::nfs::platform::render::MapAccess::Write);
    int stride = Global<int>(NFS_AT(data_008F9AF0));
    void* const pixels = work.Cell<void*>(Workspace::Bits);
    work.Cell<void*>(Workspace::SquarePixels) = pixels;
    unsigned row = 0;
    work.Cell<unsigned>(Workspace::Sample) = row;
    if (stride > 0) {
        do {
            unsigned column = 0;
            work.Cell<unsigned>(Workspace::Coordinate) = column;
            if (stride > 0) {
                work.StoreFloat(Workspace::RowCoordinate,
                    static_cast<long double>(work.Cell<int>(Workspace::Sample)));
                do {
                    const unsigned colour = SampleSquare(work);
                    // 6C368B: retain the previous stride through all pixel
                    // calls. The lock-frame pixels cell is read only now.
                    const unsigned index = static_cast<unsigned>(stride) * column + row;
                    void* const destination = work.Cell<void*>(Workspace::SquarePixels);
                    StorePixel(destination, index, colour);
                    stride = Global<int>(NFS_AT(data_008F9AF0));
                    ++column;
                    work.Cell<unsigned>(Workspace::Coordinate) = column;
                } while (static_cast<int>(column) < stride);
            }
            ++row;
            work.Cell<unsigned>(Workspace::Sample) = row;
        } while (static_cast<int>(row) < stride);
    }
    // Native unlock selects the current global, rather than the locked one.
    ::nfs::platform::render::UnlockTexture(Global<void*>(NFS_AT(bss_0098298C)), 0);
}

void* ColourGradingTables::PublishSquareCache() {
    const unsigned first = Global<unsigned>(NFS_AT(data_008F94B0));
    const unsigned second = Global<unsigned>(NFS_AT(data_008F94B4));
    const unsigned third = Global<unsigned>(NFS_AT(data_008F94B8));
    Global<unsigned>(shader_texture_state::ColourWordAddress(0)) = first;
    const unsigned fourth = Global<unsigned>(NFS_AT(data_008F94BC));
    Global<unsigned>(shader_texture_state::ColourWordAddress(3)) = fourth;
    Global<unsigned>(shader_texture_state::ColourWordAddress(1)) = second;
    void* const ramp = PostprocessTargets::ColourRamp();
    Global<unsigned>(shader_texture_state::ColourWordAddress(2)) = third;
    return ramp;
}

long double ColourGradingTables::ShapeRamp(long double sample) {
    // Native AH masks send unordered samples into the rational branch.
    if (sample <= Zero()) return Zero();
    const float one = One();
    if (sample >= one) return one;
    const long double bend = static_cast<long double>(one) /
        RampBend() - Global<float>(NFS_AT(earlySharedFloatTwo));
    const long double remaining = static_cast<long double>(One()) - sample;
    return sample / (bend * remaining + One());
}

void ColourGradingTables::BuildRamp(Workspace& work, void* texture) {
    // Both locks receive exactly the same output address and preceding cells.
    ::nfs::platform::render::MapTexture(texture, 0, work.LockResult(), ::nfs::platform::render::MapAccess::Write);
    int count = Global<int>(NFS_AT(data_008F9AF8));
    void* const pixels = work.Cell<void*>(Workspace::Bits);
    unsigned index = 0;
    work.Cell<unsigned>(Workspace::Sample) = index;
    if (count > 0) {
        do {
            const long double numerator = work.Cell<int>(Workspace::Sample);
            const long double denominator =
                static_cast<long double>(Global<int>(NFS_AT(data_008F9AF8))) - One();
            const long double sample = numerator / denominator;
            const long double shaped = ShapeRamp(sample);
            const unsigned straight = ResponseByte(sample);
            const unsigned curved = ResponseByte(shaped);
            StorePixel(pixels, index,
                (straight << 24) | (straight << 16) | (straight << 8) | curved);
            count = Global<int>(NFS_AT(data_008F9AF8));
            ++index;
            work.Cell<unsigned>(Workspace::Sample) = index;
        } while (static_cast<int>(index) < count);
    }
    ::nfs::platform::render::UnlockTexture(PostprocessTargets::ColourRamp(), 0);
}

void ColourGradingTables::PublishRampCache() {
    // The cache stores the input word without passing it through x87.
    typedef unsigned RampWord __attribute__((may_alias));
    const auto* bits = reinterpret_cast<const volatile RampWord*>(&RampBend());
    Global<unsigned>(NFS_AT(bss_00982C5C)) = *bits;
}

void BuildGradeTables_6c3570() { ColourGradingTables::Rebuild(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006c3570, nfs::render::BuildGradeTables_6c3570);
NFS_DIAGNOSTIC_CODE(0x006c3570, nfs::render::BuildGradeTables_6c3570);
