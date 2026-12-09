#include "platform/render/materials.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/attrib/original_data/fog_sampling_coefficients.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/attrib/instances/attrib.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/shaders/shader_registry.h"
#include "platform/render.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// 0x006D6CF0, 1266 bytes, 316 instructions, cdecl, bare `ret` at 0x006D71E1,
// no arguments -- the body never reads a slot of the incoming frame. One
// caller: 0x006DE300.
//
// The frame is aligned, so the offsets below are taken from the aligned esp
// and not from the entry esp: `push ebp; mov ebp,esp; and esp,0xfffffff0`
// leaves P, then `push -1`, `push 0x87E428`, `push fs:0`, `sub esp,0xBC`,
// `push esi` and `push edi` put esp at A = P-0xD0. The epilogue agrees:
// `mov ecx,[esp+0xc4]` reads A+0xC4 = P-0xC, the saved fs:0. A+0x00 and
// A+0x04 hold the two saved registers.
//
//   A+0x0C   the phase parameter, moved in as a word and read as a float
//   A+0x10   the scale of the high block, already multiplied by 0.01
//   A+0x14   the four words of the high colour (attribute 0x2CF0B378)
//   A+0x24   the word the last publish sends by value; 1.0f unless the
//            override arm below replaces it
//   A+0x28   the scale of the low block, already multiplied by 0.01
//   A+0x2C   the fourth word of the phase block, moved as a word
//   A+0x30   the four words of the low colour (attribute 0xA450F56C)
//   A+0x40   the three per-channel sums, published as a float4
//   A+0x5C   a CollectionHandle, 0x14 bytes
//   A+0x70   the phase float4
//   A+0x88   the span between the two override floats, kept as a double
//   A+0x90   the three reciprocals of the sums
//   A+0xA0   the high block scaled by 0x008AFB58
//   A+0xB0   the low block scaled by 0x008AFB5C
//
// Four of the five published blocks are laid out as float4 in the frame --
// the gaps at A+0x4C, A+0x9C, A+0xAC and A+0xBC are exactly one word each --
// but only three words of each are written, and on the disabled arm not even
// those. The fourth word is left where the original leaves it.
//
// What the body does. It binds a handle to the collection whose name hashes
// to 0xCE3B435B -- `fog` in the attribute dictionary -- and from there fills
// two colours, two scales, a phase parameter and a flag. Which source they
// come from is decided by the byte at 0x00901934: when it is set the whole
// set is copied out of the object at [0x009B392C] +0x70..+0xA0 instead,
// which is the same set in the same order (the two colours at +0x70 and
// +0x80, the two scales at +0x90 and +0x94, the phase parameter at +0x9C and
// the by-value word at +0xA0), so the two arms are one shape and not two.
// The scales are multiplied by the 0.01 at 0x00890DC4 on both arms, which is
// what says the attribute is written in percent.
//
// Both arms leave the fourth word of the low colour in st(0) rather than in
// the frame: the override arm never stores A+0x3C at all (`fld [eax+0x7c]`
// at 0x006D6D60 and nothing else), and the attribute arm stores it and reads
// it straight back (`fld [esp+0x3c]` at 0x006D6EEA). A float that goes to
// memory and comes back is the same float, so the two are written here as
// one array element.
//
// The two intensities. Each is `scale * span + 0x00901938` where span is the
// double at A+0x88, the difference of the floats at 0x0090193C and
// 0x00901938 taken wide and stored as a double at 0x006D6D43. The high one
// is guarded: `fcomp ds:0x890968` against nought, `test ah,0x41` and `jne`
// at 0x006D6EFE. The mask takes C3 and C0 together, so "equal", "less" and
// "unordered" all leave through the jump and only a strictly positive,
// ordered scale is carried through the product -- plain `scale > 0.0f`, false
// on a NaN exactly as C++ has it. The other arm answers with the double at
// 0x008942E0, which is nought. The low intensity has no guard.
//
// The eight globals at 0x008FAE04..0x008FAE20 are the two colours scaled by
// their intensities, low first and high second, interleaved the way the
// original interleaves them.
//
// The flag at 0x110882D5 (one byte, default from Attrib_DefaultValuePtr(1))
// goes to 0x008FAE38 and decides the three derived blocks: per channel the
// sum of the two scaled colours, the reciprocal of that sum, and each colour
// scaled by its own constant -- 0x008AFB5C = 3/(16*pi) for the low one and
// 0x008AFB58 = 1/(4*pi) for the high one. When the flag is clear only the
// three sums are written, and they are written as nought.
//
// The phase block is built whatever the flag says: (1-g)^2, g*g+1 and -2*g
// off the parameter at A+0x0C, with the fourth word taken from A+0x2C when
// the flag is set and nought when it is not. Those three are the
// coefficients of a Henyey-Greenstein denominator, which is the reading the
// -2.0 at 0x00890E94 and the two pi constants agree on.
//
// The publish. `esi` is the object at [0x0093DE78]; +0x44 is a table of
// parameter ids and +0x48 the thing that takes them. Six blocks go through
// slot 0x88 and the by-value word through slot 0x78, with the ids at +0x63C,
// +0x664, +0x68C, +0x6B4, +0x6DC, +0xEAC and +0x704. The sixth publishes the
// literal 0x008FAE24, a global this body never writes.
//
// Both slots clean their own three words: the original adjusts esp after none
// of the seven calls, and the `lea ecx,[esp+0x5c]` at 0x006D71BA that finds
// the handle again proves esp came back on its own. The object is a real
// vtable -- `mov edx,[eax]` then `call [edx+0x88]` is two dereferences -- but
// it does not travel in ecx: ecx carries the parameter id and the object is
// pushed as the first stack word.
//
// The MSVC exception frame and the state word at A+0xCC are not reproduced;
// the module is built -fno-exceptions and the handle is released by hand on
// the one path this body has.
//
// Rounding: every `fst`/`fstp` of the original into a slot goes through a
// volatile float, and the two intensities and the (1-g) of the phase block
// are named `long double` because the original keeps them on the coprocessor
// stack across several uses.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. Naming a local `float` is
// not a narrowing at -O3 when the expression is made of floats, and neither
// is a cast from a wider one; the volatile slot is the only thing that always
// narrows.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The original effect slots +0x88 (SetVector) and +0x78 (SetFloat)
// are dispatched by the platform renderer. The scalar argument remains a
// raw word so its floating-point representation and call ABI are preserved.

// The attribute read the original spells out six times: ask the bound
// handle, and where it answers nothing take the block of defaults instead.
inline void* Attribute(CollectionHandle* handle, unsigned key, unsigned size) {
    void* const value = GetValuePtr(handle, key, 0);
    return value != nullptr ? value : DefaultValuePtr(size);
}

inline void PublishBlock(void* owner, unsigned id_offset, const void* value) {
    void* const table = At<void*>(owner, 0x44);
    void* const effect = At<void*>(owner, 0x48);
    ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(At<void*>(table, id_offset)), value);
}

inline void PublishWord(void* owner, unsigned id_offset, unsigned value) {
    void* const table = At<void*>(owner, 0x44);
    void* const effect = At<void*>(owner, 0x48);
    ::nfs::platform::render::MaterialSetFloatWords(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(At<void*>(table, id_offset)), value);
}

}  // namespace

void PublishFogConstants_6d6cf0() {
    CollectionHandle fog;
    CollectionHandle::BindEnvironmentEffects(&fog, 0xce3b435bu);

    // The span the two intensities are stretched over, taken wide and kept as
    // a double: `fstp QWORD PTR [esp+0x88]` at 0x006D6D43.
    const double span = static_cast<double>(Wide(NFS_OBJ(data_0090193C)) -
                                            NFS_OBJ(data_00901938));

    float low[4];
    float high[4];
    float low_scale;
    float high_scale;
    float phase_parameter;
    unsigned phase_tail;
    unsigned by_value = 0x3f800000u;

    if (Global<unsigned char>(NFS_AT(data_00901934)) != 0u) {
        // The override object. Everything comes out of one block and nothing
        // is asked of the attribute system.
        void* const source = ::nfs::render::CurrentSkyLightingState();
        ::nfs::StoreWord(&low[0], 0, At<unsigned>(source, 0x70));
        ::nfs::StoreWord(&low[1], 0, At<unsigned>(source, 0x74));
        ::nfs::StoreWord(&low[2], 0, At<unsigned>(source, 0x78));
        low[3] = At<float>(source, 0x7c);
        ::nfs::StoreWord(&high[0], 0, At<unsigned>(source, 0x80));
        ::nfs::StoreWord(&high[1], 0, At<unsigned>(source, 0x84));
        ::nfs::StoreWord(&high[2], 0, At<unsigned>(source, 0x88));
        ::nfs::StoreWord(&high[3], 0, At<unsigned>(source, 0x8c));
        low_scale = Narrow(Wide(At<float>(source, 0x90)) *
                           NFS_OBJ(earlySharedFloat0p01));
        high_scale = Narrow(Wide(At<float>(source, 0x94)) *
                            NFS_OBJ(earlySharedFloat0p01));
        phase_tail = At<unsigned>(source, 0x98);
        ::nfs::StoreWord(&phase_parameter, 0, At<unsigned>(source, 0x9c));
        by_value = At<unsigned>(source, 0xa0);
    } else {
        high_scale = Narrow(
            Wide(*static_cast<const float*>(Attribute(&fog, 0xc8baf5d6u, 4u))) *
            NFS_OBJ(earlySharedFloat0p01));
        low_scale = Narrow(
            Wide(*static_cast<const float*>(Attribute(&fog, 0x555fd699u, 4u))) *
            NFS_OBJ(earlySharedFloat0p01));

        const unsigned* words =
            static_cast<const unsigned*>(Attribute(&fog, 0x2cf0b378u, 0x10u));
        ::nfs::StoreWord(&high[0], 0, words[0]);
        ::nfs::StoreWord(&high[1], 0, words[1]);
        ::nfs::StoreWord(&high[2], 0, words[2]);
        ::nfs::StoreWord(&high[3], 0, words[3]);

        words = static_cast<const unsigned*>(Attribute(&fog, 0xa450f56cu, 0x10u));
        ::nfs::StoreWord(&low[0], 0, words[0]);
        ::nfs::StoreWord(&low[1], 0, words[1]);
        ::nfs::StoreWord(&low[2], 0, words[2]);
        ::nfs::StoreWord(&low[3], 0, words[3]);

        ::nfs::StoreWord(
            &phase_parameter, 0,
            *static_cast<const unsigned*>(Attribute(&fog, 0xdba22a95u, 4u)));
        phase_tail =
            *static_cast<const unsigned*>(Attribute(&fog, 0x2f70d78au, 4u));
    }

    const long double high_intensity =
        (high_scale > 0.0f)
            ? Wide(high_scale) * span + NFS_OBJ(data_00901938)
            : NFS_OBJ(sharedDoubleZero);
    const long double low_intensity =
        Wide(low_scale) * span + NFS_OBJ(data_00901938);

    NFS_OBJ(data_008FAE14) = Narrow(high_intensity * high[0]);
    NFS_OBJ(data_008FAE04) = Narrow(low_intensity * low[0]);
    NFS_OBJ(data_008FAE18) = Narrow(high_intensity * high[1]);
    NFS_OBJ(data_008FAE08) = Narrow(low_intensity * low[1]);
    NFS_OBJ(data_008FAE1C) = Narrow(high_intensity * high[2]);
    NFS_OBJ(data_008FAE0C) = Narrow(low_intensity * low[2]);
    NFS_OBJ(data_008FAE20, .field_00) = Narrow(high_intensity * high[3]);
    NFS_OBJ(data_008FAE10) = Narrow(low_intensity * low[3]);

    const unsigned char enabled =
        *static_cast<const unsigned char*>(Attribute(&fog, 0x110882d5u, 1u));
    Global<unsigned char>(NFS_AT(data_008FAE38)) = enabled;

    float sums[4];
    float reciprocals[4];
    float scaled_high[4];
    float scaled_low[4];

    if (enabled != 0u) {
        sums[0] = Narrow(Wide(NFS_OBJ(data_008FAE04)) +
                         NFS_OBJ(data_008FAE14));
        reciprocals[0] = Narrow(Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / sums[0]);
        scaled_low[0] = Narrow(Wide(NFS_OBJ(data_008FAE04)) *
                               NFS_OBJ(fogLowSampleScale));
        scaled_high[0] = Narrow(Wide(NFS_OBJ(data_008FAE14)) *
                                NFS_OBJ(fogHighSampleScale));

        sums[1] = Narrow(Wide(NFS_OBJ(data_008FAE08)) +
                         NFS_OBJ(data_008FAE18));
        reciprocals[1] = Narrow(Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / sums[1]);
        scaled_low[1] = Narrow(Wide(NFS_OBJ(data_008FAE08)) *
                               NFS_OBJ(fogLowSampleScale));
        scaled_high[1] = Narrow(Wide(NFS_OBJ(data_008FAE18)) *
                                NFS_OBJ(fogHighSampleScale));

        sums[2] = Narrow(Wide(NFS_OBJ(data_008FAE0C)) +
                         NFS_OBJ(data_008FAE1C));
        reciprocals[2] = Narrow(Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / sums[2]);
        scaled_low[2] = Narrow(Wide(NFS_OBJ(data_008FAE0C)) *
                               NFS_OBJ(fogLowSampleScale));
        scaled_high[2] = Narrow(Wide(NFS_OBJ(data_008FAE1C)) *
                                NFS_OBJ(fogHighSampleScale));
    } else {
        sums[0] = 0.0f;
        sums[1] = 0.0f;
        sums[2] = 0.0f;
    }

    float phase[4];
    const long double headroom =
        Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - phase_parameter;
    phase[0] = Narrow(headroom * headroom);
    phase[1] = Narrow(Wide(phase_parameter) * phase_parameter +
                      NFS_OBJ(sharedUnitAndBaseInterface, .unity));
    phase[2] =
        Narrow(Wide(phase_parameter) * NFS_OBJ(earlySharedFloatNegativeTwo));
    ::nfs::StoreWord(&phase[3], 0, enabled != 0u ? phase_tail : 0u);

    void* const owner = ::nfs::render::ShaderRegistry::Read(0);
    PublishBlock(owner, 0x63c, sums);
    PublishBlock(owner, 0x664, reciprocals);
    PublishBlock(owner, 0x68c, scaled_low);
    PublishBlock(owner, 0x6b4, scaled_high);
    PublishBlock(owner, 0x6dc, phase);
    PublishBlock(owner, 0xeac, reinterpret_cast<const void*>(NFS_AT(data_008FAE20, 0x4)));
    PublishWord(owner, 0x704, by_value);

    HandleRelease(&fog);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006d6cf0, nfs::attrib::PublishFogConstants_6d6cf0);
NFS_DIAGNOSTIC_CODE(0x006d6cf0, nfs::attrib::PublishFogConstants_6d6cf0);
