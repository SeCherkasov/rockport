#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/postprocess/colour_treatment_renderer.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/passes/blended_pass_renderer.h"
#include "game/render/passes/tinted_surface_renderer.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstddef>

namespace nfs::render {

struct __attribute__((may_alias)) ColourTreatmentRenderer::RenderArguments {
    unsigned unused;
    volatile unsigned char direct;
    unsigned char padding[3];
    volatile unsigned gate;
};

namespace {

template <class T>
volatile T& At(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) { return At<T>(reinterpret_cast<void*>(address)); }

const volatile float& FirstChannelWeight() {
    static constexpr float weight = std::bit_cast<float>(0x3eaaa64cu);
    return weight;
}

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

int NextSurface(unsigned counter) {
    // INC wraps before the native signed remainder, including INT_MAX.
    return static_cast<int>(counter + 1u) % 2;
}

}  // namespace

bool ColourTreatmentRenderer::Enabled() {
    static constinit volatile unsigned char enabled = 1;
    return enabled != 0;
}

unsigned ColourTreatmentRenderer::BuildColour(void* parameters, RenderArguments& arguments) {
    const long double first = At<float>(parameters, 0xa0);
    const long double weightedFirst = first * FirstChannelWeight();
    const long double second = At<float>(parameters, 0xa4);
    const long double weightedSecond = second * Global<float>(NFS_AT(rdata_008AFB28));
    const long double firstPair = weightedFirst + weightedSecond;
    const long double third = At<float>(parameters, 0xa8);
    const long double weightedThird = third * Global<float>(NFS_AT(rdata_008AFB24));
    const long double mean = firstPair + weightedThird;

    const long double one = Global<float>(NFS_AT(sharedUnitAndBaseInterface));
    const long double rest = one - Global<float>(NFS_AT(data_00901930));
    // Native reuses the incoming gate word, rather than a private float slot.
    At<float>(&arguments, 8) = Narrow(rest);
    const long double bias = mean * Global<float>(NFS_AT(data_00901930));
    const long double level = Global<float>(NFS_AT(data_0090192C));
    const long double gain = level * Global<float>(NFS_AT(sharedUnsignedByteMaximum));

    unsigned components[3];
    for (unsigned index = 0; index != 3; ++index) {
        const long double retained = At<float>(&arguments, 8);
        const long double channel = At<float>(parameters, 0xa0 + index * 4u);
        components[index] = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
            (retained * channel + bias) * gain));
    }
    return ((components[0] & 0xffu) << 16) |
           ((components[1] & 0xffu) << 8) | (components[2] & 0xffu);
}

void ColourTreatmentRenderer::PublishColour(unsigned colour, unsigned char direct) {
    if (direct != 0) {
        TintedSurfaceRenderer::Render(Global<void*>(NFS_AT(bss_00982A28)), nullptr,
                                      colour, 1, 9, 3, 0);
        return;
    }
    const int index = NextSurface(Global<unsigned>(NFS_AT(bss_00982C60)));
    void* const target = Global<void*>(shader_texture_state::SurfaceAddress() +
                                       static_cast<unsigned>(index) * 4u);
    TintedSurfaceRenderer::Render(target, nullptr, colour, 1, 9, 3, 0);
    Global<int>(NFS_AT(bss_00982C60)) =
        NextSurface(Global<unsigned>(NFS_AT(bss_00982C60)));
}

void ColourTreatmentRenderer::RenderBorrowed(void* parameters, RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 12);
    static_assert(offsetof(RenderArguments, direct) == 4);
    static_assert(offsetof(RenderArguments, gate) == 8);
    if (!Enabled()) return;
    const unsigned mode = Global<unsigned>(NFS_AT(data_00901828));
    const unsigned char enabled = At<unsigned char>(&arguments, 8);
    if (enabled == 0) {
        if (mode != 0) BlendedPassRenderer::Render(parameters, arguments.direct);
        return;
    }
    const unsigned colour = BuildColour(parameters, arguments);
    PublishColour(colour, arguments.direct);
}

void ColourTreatmentRenderer::Render(void* parameters, unsigned char direct, unsigned char enabled) {
    RenderArguments arguments{0, direct, {}, enabled};
    RenderBorrowed(parameters, arguments);
}

struct ColourTreatmentRendererEntry {
    static __attribute__((noinline, used)) void Render(void* self, void* arguments) {
        ColourTreatmentRenderer::RenderBorrowed(self,
            *static_cast<ColourTreatmentRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void NFS_THISCALL PublishColour_6d57c0(
        [[maybe_unused]] void* self, [[maybe_unused]] unsigned unused,
        [[maybe_unused]] unsigned direct, [[maybe_unused]] unsigned enabled) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $12"
                 :: "i"(&ColourTreatmentRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d57c0, nfs::render::PublishColour_6d57c0);
NFS_DIAGNOSTIC_CODE(0x006d57c0, nfs::render::PublishColour_6d57c0);
