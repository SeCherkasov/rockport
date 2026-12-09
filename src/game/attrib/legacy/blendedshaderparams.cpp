#include "game/render/lighting/xbox360_environment.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/lighting/colour_curve_strip.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"
#include "game/attrib/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
Collection* FindCollection(unsigned class_key, unsigned collection_key);
CollectionHandle* NFS_THISCALL HandleInit(CollectionHandle* self, Collection* collection, unsigned unknown_0c, void* unknown_00);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// 0x006D4EF0, 1242 bytes, thiscall, `ret 0x4`. Its one caller, 0x006D53D0,
// reaches it at 0x006D54E8 with `push esi; mov ecx,ebp`, so the object is the
// caller's ebp and the one stack word is its esi -- a frame record whose +0x44
// and +0x48 are the two objects this body publishes through. No caller reads
// eax (0x006D54ED reads a stack slot next), and the original leaves only
// whatever HandleRelease left there, so the answer is void.
//
// The body opens with an aligned frame and the MSVC exception frame on top of
// it: `push ebp; mov ebp,esp; and esp,-0x10`, then `push -1`, `push 0x87E360`,
// `push fs:0`, `mov fs:0,esp`. The exception frame is not reproduced -- the
// module is built -fno-exceptions, and its one job is to release the handle
// below on a throw this build cannot produce. The `mov [esp+0x4C],N` stores
// are its trylevel and are inert on the path that returns. Because the frame
// is aligned, every local is counted here from the aligned base A:
//
//   A-0x40  the first blend, `fst`-parked at 0x006D4F4A and 0x006D4F9C
//   A-0x3C  the 0x94 product (0x006D4FEA), then the complement of the top
//           value (0x006D50BC) -- two separate lives in one slot
//   A-0x38  the complement of the first blend (0x006D4FBE), read again at
//           0x006D536C, four publishes later
//   A-0x34..A-0x28  the four-float vector every `[vtable+0x88]` call is given
//   A-0x24..A-0x11  the CollectionHandle
//   A-0x0C  the saved fs:0 chain, A-0x04 the trylevel
//
// What it does: it publishes fourteen shader parameters on the object at
// frame+0x48. Two globals steer it -- the byte at 0x008F9B5D, read fresh
// three times (0x006D4F2A, 0x006D505A, 0x006D510C), and whether the word at
// [0x0093DEB8]+0x28 is one (0x006D4F2F), which picks between two sets of the
// tuning floats at 0x009018F4..0x00901928. The vtable of the target is used
// three ways, and none of them puts the object in ecx: `mov ecx,[eax]` loads
// the table and the object is pushed as the first stack word, so all three
// are stdcall over an explicit self.
//   +0x78   one float          (six calls)
//   +0x88   a pointer to four  (six calls)
//   +0xD0   a pointer          (two calls)
//
// The vector local is deliberately not cleared between publishes. 0x006D52FF
// writes 1.0f into its fourth word and the three publishes after it --
// 0x006D530A, 0x006D5366, 0x006D538E -- write only the first three, so that
// 1.0f stands in all four. Clearing it would change what the shader gets.
//
// Six fields travel as raw words rather than through the coprocessor -- +0x90
// at 0x006D4F50, +0x170 at 0x006D5199, +0x178 at 0x006D5283 and 0x006D5294,
// +0x17C at 0x006D51D0, and the attribute's own word at 0x006D526A -- so they
// are copied here the same way. A float that goes through the coprocessor
// comes back quiet, and these do not go through it.
//
// The `fild`/`jge`/`fadd 0x00891214` at 0x006D507D..0x006D5085 is the
// unsigned widening of the counter at 0x00982C78: 0x00891214 holds 2^32, and
// the branch is on the sign of the word, not on the value. It is written out
// rather than as a cast to unsigned because that is the shape the original
// has.
//
// Two flag tests decide branches, and both are `test ah,0x41`:
//   0x006D5099  with `jne` -- ZF is set only when both bits are clear, that
//               is only on "greater", so the zeroing below happens exactly
//               when the scaled counter is above one and a NaN keeps its
//               value.
// The rest of the branches are integer.
//
// 0x006D5050 loads ds:0x00925E90 into eax and 0x006D5055 overwrites its low
// byte five instructions before eax is reassigned; nothing reads it. The load
// is dead and is not reproduced.
//
// Colour-strip baking is owned by render::ColourCurveStrip.

namespace nfs::attrib {
namespace {

bool UseBlendedShaderTuning() {
    static constinit volatile unsigned char enabled = 1;
    return enabled != 0;
}

inline long double Wide(float value) { return value; }

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float AsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

// The original effect slots +0x78, +0x88 and +0xD0 are dispatched by
// the platform renderer, which accepts native effect handles as well as D3D9.
void SetFloat(void* effect, unsigned handle, float value) {
    ::nfs::platform::render::MaterialSetFloat(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(handle)), value);
}

void SetVector(void* effect, unsigned handle, const float* value) {
    ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(handle)), value);
}

void SetPointer(void* effect, unsigned handle, void* value) {
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(handle)), value);
}

using FindCollectionFn = Collection*(unsigned class_key,
                                     unsigned collection_key);
using HandleInitFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                                    Collection* collection,
                                                    unsigned unknown_0c,
                                                    void* unknown_00);
using DefaultFn = void*(unsigned size);
using ReleaseFn = void NFS_THISCALL(CollectionHandle* self);

}  // namespace

void NFS_THISCALL PublishBlendedShaderParameters_6d4ef0(void* self,
                                                        void* frame) {
    // 0x006D4F17 and 0x006D4F1F, before anything else.
    float vector[4];
    vector[3] = 0.0f;
    vector[2] = 0.0f;

    const bool second = At<int>(::nfs::render::ShaderRegistry::Read(16), 0x28u) == 1;

    volatile float firstSlot;
    if (UseBlendedShaderTuning()) {
        if (second) {
            firstSlot = Wide(Constant(NFS_AT_INT(data_00901928))) * At<float>(self, 0x90u);
        } else {
            firstSlot = AsFloat(At<unsigned>(self, 0x90u));
        }
    } else if (second) {
        const long double span =
            Wide(Constant(NFS_AT_INT(data_00901924))) - Constant(NFS_AT_INT(data_00901920));
        firstSlot = (Wide(Constant(NFS_AT_INT(data_00901924))) -
                     Wide(::nfs::render::PublishedRenderPass().blendScale) * span) *
                    At<float>(self, 0x90u);
    } else {
        const long double span =
            Wide(Constant(NFS_AT_INT(data_0090191C))) - Constant(NFS_AT_INT(data_00901918));
        firstSlot = (Wide(Constant(NFS_AT_INT(data_0090191C))) -
                     Wide(::nfs::render::PublishedRenderPass().blendScale) * span) *
                    At<float>(self, 0x90u);
    }
    const float first = firstSlot;

    // 0x006D4FBE is `fst` into A-0x38 and 0x006D4FC3 is `fstp` of the same
    // still-wide value into the vector: one narrowing, written twice.
    volatile float complementSlot = Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - first;
    const float firstComplement = complementSlot;

    vector[0] = first;
    vector[1] = firstComplement;
    SetVector(At<void*>(frame, 0x48u), At<unsigned>(self, 0x1fcu), vector);

    volatile float scaledSlot =
        Wide(Constant(NFS_AT_INT(data_0090190C, __builtin_offsetof(::nfs::copy::Data_0090190C, field_08)))) * At<float>(self, 0x94u);
    const float scaled = scaledSlot;
    SetFloat(At<void*>(frame, 0x48u), At<unsigned>(self, 0x200u),
             second ? static_cast<float>(Wide(scaled) * Constant(NFS_AT_INT(sharedGeneralHalf)))
                    : scaled);

    const long double luminance =
        (Wide(At<float>(self, 0xa0u)) * Constant(NFS_AT_INT(rdata_008AFB20)) +
         Wide(At<float>(self, 0xa4u)) * Constant(NFS_AT_INT(rdata_008AFB1C))) +
        Wide(At<float>(self, 0xa8u)) * Constant(NFS_AT_INT(rdata_008AFB18));

    const float reach = second ? Constant(NFS_AT_INT(data_0090190C, __builtin_offsetof(::nfs::copy::Data_0090190C, field_04))) : Constant(NFS_AT_INT(data_0090190C));
    const long double blend =
        (Wide(reach) - Constant(NFS_AT_INT(data_00901908))) * ::nfs::render::PublishedRenderPass().blendScale +
        Constant(NFS_AT_INT(data_00901908));
    // 0x006D5062, on the common path.
    ::nfs::StoreWordAt(NFS_AT(data_009018FC, 0x8), 0x3f800000u);

    long double top = blend;
    if (UseBlendedShaderTuning()) {
        // 0x006D5079 throws the blend away and takes the counter instead.
        const int raw = NFS_OBJ(bss_00982C78);
        long double counted = static_cast<long double>(raw);
        if (raw < 0) {
            counted += Constant(NFS_AT_INT(sharedUnsigned32WrapFloat));
        }
        counted *= Constant(NFS_AT_INT(earlySharedFloat0p001));
        if (counted > Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
            counted = Constant(NFS_AT_INT(sharedFloatZero));
        }
        top = counted;
    }

    volatile float topComplementSlot = Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - top;
    const float topComplement = topComplementSlot;
    const long double weighted = luminance * top;

    vector[0] = Wide(topComplement) * At<float>(self, 0xa0u) + weighted;
    vector[1] = Wide(topComplement) * At<float>(self, 0xa4u) + weighted;
    vector[2] = Wide(topComplement) * At<float>(self, 0xa8u) + weighted;
    vector[3] = Wide(topComplement) * At<float>(self, 0xacu) + weighted;
    SetVector(At<void*>(frame, 0x48u), At<unsigned>(self, 0x204u), vector);

    if (!UseBlendedShaderTuning()) {
        if (second) {
            const long double span =
                Wide(Constant(NFS_AT_INT(data_009018FC, __builtin_offsetof(::nfs::copy::Data_009018FC, field_04)))) - Constant(NFS_AT_INT(data_009018FC));
            At<float>(self, 0x98u) = Wide(Constant(NFS_AT_INT(data_009018FC, __builtin_offsetof(::nfs::copy::Data_009018FC, field_04)))) -
                                     Wide(::nfs::render::PublishedRenderPass().blendScale) * span;
        } else {
            const long double span =
                Wide(Constant(NFS_AT_INT(data_009018F8))) - Constant(NFS_AT_INT(data_009018F4));
            At<float>(self, 0x98u) = Wide(Constant(NFS_AT_INT(data_009018F8))) -
                                     Wide(::nfs::render::PublishedRenderPass().blendScale) * span;
        }
    }

    // 0x006D5157 moves the word rather than reloading it, and 0x006D5163
    // reads the same four bytes as a float two instructions later. Written
    // here as one float on both sides: the store above is a `fstp`, so the
    // bits are the coprocessor's own and a word read would only be a second
    // type at the same address -- the pair `make types` calls dangerous,
    // because the read has to see the write above it.
    volatile float levelComplementSlot =
        Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - At<float>(self, 0x98u);
    vector[0] = At<float>(self, 0x98u);
    vector[1] = levelComplementSlot;
    vector[3] = 0.0f;
    vector[2] = 0.0f;
    SetVector(At<void*>(frame, 0x48u), At<unsigned>(self, 0x208u), vector);

    SetFloat(At<void*>(frame, 0x48u), At<unsigned>(self, 0x210u),
             AsFloat(At<unsigned>(self, 0x170u)));
    SetFloat(At<void*>(frame, 0x48u), At<unsigned>(self, 0x214u),
             static_cast<float>(Wide(At<float>(self, 0x174u)) +
                                Constant(NFS_AT_INT(sharedUnitAndBaseInterface))));
    SetFloat(At<void*>(frame, 0x48u), At<unsigned>(self, 0x21cu),
             AsFloat(At<unsigned>(self, 0x17cu)));

    const unsigned gate = ::nfs::render::AccumulationBuffer::PendingFlush();

    // 0x006D51EC pushes four words and cleans only two: the upper pair is
    // already the third and fourth argument of the HandleInit that follows.
    CollectionHandle handle;
    ::nfs::Named<HandleInitFn>(&::nfs::attrib::HandleInit)(
        &handle,
        ::nfs::Named<FindCollectionFn>(&::nfs::attrib::FindCollection)(0x6ab2d241u, 0xbfa7b6acu),
        0u, nullptr);
    if (handle.base == 0) {
        handle.base = reinterpret_cast<unsigned>(
            ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0x50u));
    }

    float trailing;
    if (gate != 0) {
        SetFloat(At<void*>(frame, 0x48u), At<unsigned>(self, 0x220u), 0.0f);
        trailing = 0.0f;
    } else {
        const void* value =
            ::nfs::render::xbox360_environment::TryGetVisualEffectOverride(handle, 0x8bc39288u);
        if (!value) value = handle.ValuePointer(0x8bc39288u, 0);
        if (value == nullptr) {
            value = ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4u);
        }
        unsigned valueWord;
        __builtin_memcpy(&valueWord, value, sizeof(valueWord));
        SetFloat(At<void*>(frame, 0x48u), At<unsigned>(self, 0x220u),
                 AsFloat(valueWord));
        trailing = AsFloat(At<unsigned>(self, 0x178u));
    }
    SetFloat(At<void*>(frame, 0x48u), At<unsigned>(self, 0x218u), trailing);

    ::nfs::StoreWordAt(NFS_AT(bss_00982C74), At<unsigned>(self, 0x178u));

    SetPointer(At<void*>(frame, 0x48u),
               At<unsigned>(At<void*>(frame, 0x44u), 0x72cu),
               At<void*>(*static_cast<void**>(At<void*>(self, 0x1f0u)),
                         0x18u));
    SetPointer(At<void*>(frame, 0x48u),
               At<unsigned>(At<void*>(frame, 0x44u), 0xd44u),
               NFS_OBJ(bss_00982900));

    const float level = At<float>(self, 0x98u);
    vector[2] = level;
    vector[1] = level;
    vector[0] = level;
    // 0x006D52FF. The three publishes after this one leave it standing.
    vector[3] = 1.0f;
    SetVector(At<void*>(frame, 0x48u), At<unsigned>(self, 0x22cu), vector);

    volatile float levelRestSlot =
        Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - At<float>(self, 0x98u);
    const float levelRest = levelRestSlot;
    vector[2] = levelRest;
    vector[1] = levelRest;
    vector[0] = levelRest;
    SetVector(At<void*>(frame, 0x48u), At<unsigned>(self, 0x230u), vector);

    vector[0] = first;
    vector[2] = first;
    vector[1] = first;
    SetVector(At<void*>(frame, 0x48u), At<unsigned>(self, 0x224u), vector);

    vector[2] = firstComplement;
    vector[1] = firstComplement;
    vector[0] = firstComplement;
    SetVector(At<void*>(frame, 0x48u), At<unsigned>(self, 0x228u), vector);

    ::nfs::render::ColourCurveStrip(self).BakeSubmitted();
    ::nfs::StoreWordAt(NFS_AT(bss_00988564), 1u);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006d4ef0, nfs::attrib::PublishBlendedShaderParameters_6d4ef0);
NFS_DIAGNOSTIC_CODE(0x006d4ef0, nfs::attrib::PublishBlendedShaderParameters_6d4ef0);
