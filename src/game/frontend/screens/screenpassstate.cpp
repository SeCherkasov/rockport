#include "platform/render/materials.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/original_data/split_record_addresses.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/shaders/xbox360_material_parameters.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "platform/render/native.h"
#include "platform/render.h"
#include "core/log.h"
// 0x006C68B0 -- set the device up for one screen pass and hand it the two
// numbers that pass draws with. cdecl with a bare `ret` at 0x006C6C9D and two
// stack arguments; its only caller, 0x006C6D10, cleans eight bytes and
// overwrites eax on the instruction after the call, so nothing comes back.
//
// The pass object the first argument points at is read for nine fields and
// nothing else: a handle reached through +0x00 then +0x18, a pair of shorts
// at +0x44 and +0x46 that give the size the pass was authored at, a mode byte
// at +0x4F, a kind byte at +0x52, three flag bytes at +0x55, +0x56 and +0x57,
// and a second pair of shorts at +0x5E and +0x60. Nothing is written back.
//
// Two globals hold the two halves of the device. 0x00982C80 is the stage: the
// device itself hangs at +0x48 and the scene at +0x44, and the stage is
// allowed to be absent -- the first call guards it, and every later reader
// does not, which is the original's own asymmetry and is kept. 0x00982BDC is
// the device reached without the stage. Both are called the same way: the
// table is the word the object itself points at, the slot is an offset into
// that table, and the object goes on the stack as the first argument, with
// the callee taking the arguments off.
//
// The middle of the body is three settings and a choice:
//
//   +0x55 == 1        a sharper pass -- 0x006C67C0 with (1, 0x5F) instead of
//                     (0, 0);
//   +0x4F bit 0       picks 1 or 3 for slot 0x114 with (0, 1, .);
//   +0x4F bit 1       picks 3 or 1 for the same slot with (0, 2, .);
//   +0x56             zero means the plain pass: slot 0xE4 gets (0x0E, 1) and
//                     0x006C6810 gets (0, 5, 6). Anything else picks a pair
//                     of blend factors out of a six-way table and passes it
//                     with a leading 1; a kind the table does not cover, and
//                     that includes every negative byte, gets the same (5, 6)
//                     the table's first and fourth entries give.
//
// The flag those two arms leave behind -- ebx in the original -- decides one
// thing much further down, and each arm answers it differently: the plain arm
// says yes only when the pass is neither sharp nor marked by bit 1 of +0x57
// and the byte at 0x008FAE44 is set; the other arm says yes only while the
// stage's word at +0x04 is 4. When +0x56 is set at all the answer is taken a
// second time, right after, and that second answer is the one that counts.
//
// What the pass draws with is a pair of floats, zeroed first and filled only
// while the scene holds something at +0xED4 and the word at 0x009017E8 is
// set. The pair is read three different ways:
//
//   +0x52 == 3        the shorts at +0x5E and +0x60, scaled by 0x008AF2BC;
//   both extents zero the two curves 0x006BC660 and 0x006BC6A0, each given the
//                     elapsed time;
//   otherwise         0x004FD2C0 twice, given the elapsed time, the extent
//                     divided by the size the pass was authored at, and the
//                     two words at 0x008FAE48 and 0x008FAE4C.
//
// The elapsed time is the counter at 0x00925AE8 scaled by 0x00890984, and the
// original narrows it with `fstp` at 0x006C6B1E before anything reads it, so
// it is taken through a volatile slot here. The two divisions are narrowed
// the same way, at 0x006C6BC3 and 0x006C6BD7.
//
// Both extent tests are `test ah,0x44` with `jp`, which lets only the equal
// case fall through: an extent that is not a number is not zero, and takes
// the third reading.
//
// The tail publishes what came out. The identity at 0x004450C0 fills a
// sixteen-float block, the pair lands in it at +0x20 and +0x24, and slots
// 0x98 and 0x88 of the device get the block and the pair. The gate on all of
// that is the word at 0x00982CCC, which this body sets on its way past and
// clears again on the way out for every pass whose kind byte is zero.

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* Identity_4450c0(void* matrix);;
using Identity_4450c0Fn = void*(void* matrix);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render



namespace nfs::frontend {
void RefreshGraphicsProfileOption();
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The slot form every device call here has: the table is the word the object
// points at, and the object itself travels on the stack.

// Slot 0xD0 of the stage's device and slot 0x104 of the plain one. Three
// stack arguments, the callee taking them off.

// Slot 0xE4: one setting and its value.

// Slot 0x114: a setting of one of the device's stages.

// Slot 0x68 takes what the scene keeps at +0x1DC and a three-way choice;
// slot 0x70 takes what it keeps at +0x9C, a fixed address and a count.

// Slots 0x98 and 0x88: the block and the pair.

// 0x006C67C0 and 0x006C6810, both cdecl with a bare `ret`.

// 0x006BC660 and 0x006BC6A0 answer one extent apiece for the elapsed time;
// 0x004FD2C0 eases one extent between two bounds. All three are thiscall --
// `ret 0x4`, `ret 0x4` and `ret 0x10` -- and the original narrows every
// answer with `fstp DWORD PTR` on the instruction after the call, so the
// answers are float and not the whole width of the register stack.
using CurveFn = float NFS_THISCALL(void*, float);
using EaseFn = float NFS_THISCALL(void*, float, float, float, float);

// 0x004450C0 writes the sixteen-float identity.
using IdentityFn = void* (float*);

constexpr auto kStage = NFS_DATA_LOCATION(bss_00982C80);
constexpr auto kDevice = NFS_DATA_LOCATION(bss_00982BDC);
constexpr auto kGateWord = NFS_DATA_LOCATION(bss_00982CCC);
constexpr auto kExtentAcross = NFS_DATA_LOCATION(bss_00982C98);
constexpr auto kExtentDown = NFS_DATA_LOCATION(bss_00982C9C);
constexpr auto kTintAllowed = NFS_DATA_LOCATION(data_008FAE44);
constexpr auto kLowBound = NFS_DATA_LOCATION(data_008FAE48);
constexpr auto kHighBound = NFS_DATA_LOCATION(data_008FAE4C);
constexpr auto kPassEnabled = NFS_DATA_LOCATION(data_009017E8);
constexpr auto kFrameCounter = NFS_DATA_LOCATION(publishedWorldClockTicks);
constexpr auto kTimeScale = NFS_DATA_LOCATION(sharedQuarterMillisecond);
constexpr auto kShortScale = NFS_DATA_LOCATION(screenPassShortScale);

}  // namespace

void Publish_6c68b0(void* pass, unsigned flags) {
    // Replace the sampled image, not the texture's material record. In
    // particular, retail 006c69b6..006c6a68 selects blending from +0x56:
    // an additive particle must retain that mode when its DDS is replaced.
    // Private pack records describe image storage and have generic alpha flags.
    void* const image = render::ResolveProfileTextureRecord(pass);
    void* const handle = At<void*>(At<void*>(image, 0x0), 0x18);
    if (handle == nullptr) {
        return;
    }
    RefreshGraphicsProfileOption();

    void* const stage = Global<void*>(NFS_LOCATION_ADDRESS(kStage));
    void* const nativeDevice = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
    if (platform::render::native::ActiveGraphicsProfile(nativeDevice) == GraphicsProfile::Xbox360) {
        auto* shader = static_cast<render::ShaderBase*>(stage);
        const unsigned issues = shader ? render::PublishXbox360TextureMaterialParameters(*shader,pass) : ~0u;
        if (issues != 0) {
            LogWarn("Xbox texture parameters: format=%u texture=0x%08x issues=0x%x",
                    shader ? shader->formatIndex : ~0u, At<unsigned>(pass,0x24),issues);
            render::profiles::FailGraphicsProfileRuntime(nativeDevice,"texture material parameter producer missing");
        }
    }
    if (stage != nullptr) {
        void* const device = At<void*>(stage, 0x48);
        void* const scene = At<void*>(stage, 0x44);
        ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(At<void*>(scene, 0x22c)), handle);
    } else {
        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        ::nfs::platform::render::SetFragmentTexture(device, 0u, handle);
    }

    const bool sharp = At<unsigned char>(pass, 0x55) == 1;
    if (sharp) {
        ::nfs::render::AlphaState::SetTest(1u, 0x5fu);
    } else {
        ::nfs::render::AlphaState::SetTest(0u, 0u);
    }

    const unsigned mode = At<unsigned char>(pass, 0x4f);
    {
        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        ::nfs::platform::render::SetSamplerProperty(device, 0u, ::nfs::platform::render::gpu::SamplerProperty::AddressU, static_cast<unsigned>((mode & 1u) ? ::nfs::platform::render::gpu::AddressMode::Repeat : ::nfs::platform::render::gpu::AddressMode::Clamp));
    }
    {
        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        ::nfs::platform::render::SetSamplerProperty(device, 0u, ::nfs::platform::render::gpu::SamplerProperty::AddressV, static_cast<unsigned>((mode & 2u) ? ::nfs::platform::render::gpu::AddressMode::Repeat : ::nfs::platform::render::gpu::AddressMode::Clamp));
    }

    const unsigned char kind = At<unsigned char>(pass, 0x56);
    bool tinted = false;
    if (kind == 0) {
        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
        ::nfs::render::AlphaState::SetBlend(0u, 5u, 6u);
        if (sharp) {
            tinted = false;
        } else if (((At<unsigned char>(pass, 0x57) >> 1) & 1u) != 0u) {
            tinted = false;
        } else {
            tinted = Global<unsigned char>(NFS_LOCATION_ADDRESS(kTintAllowed)) != 0;
        }
    } else {
        void* const present = Global<void*>(NFS_LOCATION_ADDRESS(kStage));
        tinted = present != nullptr && At<int>(present, 0x4) == 4;
        unsigned source = 5u;
        unsigned destination = 6u;
        switch (static_cast<int>(static_cast<signed char>(kind)) - 1) {
            case 0:
                source = 5u;
                destination = 6u;
                break;
            case 1:
                source = 5u;
                destination = 2u;
                break;
            case 2:
                source = 1u;
                destination = 4u;
                break;
            case 4:
                source = 7u;
                destination = 8u;
                break;
            case 5:
                source = 7u;
                destination = 2u;
                break;
            default:
                break;
        }
        ::nfs::render::AlphaState::SetBlend(1u, source, destination);
    }

    if (At<unsigned char>(pass, 0x56) != 0) {
        const bool matched = At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kStage)), 0x4) == 4;
        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        tinted = matched && Global<unsigned char>(NFS_LOCATION_ADDRESS(kTintAllowed)) != 0;
        ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
    }

    {
        void* const present = Global<void*>(NFS_LOCATION_ADDRESS(kStage));
        void* const scene = At<void*>(present, 0x44);
        void* const target = At<void*>(scene, 0x1dc);
        if (target != nullptr) {
            auto choice = ::nfs::platform::render::gpu::CullMode::None;
            const int policy = static_cast<int>(::nfs::render::PublishedRenderPass().tintMode);
            if (tinted && policy != 1) {
                const unsigned taken = ((flags >> 18) & 1u) ^
                                       (policy == 2 ? 1u : 0u);
                choice = taken != 0u
                    ? ::nfs::platform::render::gpu::CullMode::Clockwise
                    : ::nfs::platform::render::gpu::CullMode::CounterClockwise;
            }
            void* const device = At<void*>(present, 0x48);
            ::nfs::platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(target), static_cast<unsigned>(choice));
        }
    }

    {
        void* const present = Global<void*>(NFS_LOCATION_ADDRESS(kStage));
        void* const device = At<void*>(present, 0x48);
        void* const scene = At<void*>(present, 0x44);
        ::nfs::platform::render::MaterialSetIntArray(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(At<void*>(scene, 0x9c)),
            ::nfs::render::AlphaState::CachedWords(), ::nfs::render::AlphaState::kCachedWordCount);
    }

    float pair[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    {
        void* const present = Global<void*>(NFS_LOCATION_ADDRESS(kStage));
        if (At<void*>(At<void*>(present, 0x44), 0xed4) != nullptr) {
            if (Global<int>(NFS_LOCATION_ADDRESS(kPassEnabled)) != 0) {
                float elapsed;
                {
                    volatile float slot = static_cast<float>(
                        static_cast<long double>(
                            Global<int>(NFS_LOCATION_ADDRESS(kFrameCounter))) *
                        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kTimeScale))));
                    elapsed = slot;
                }
                if (At<unsigned char>(pass, 0x52) == 3) {
                    const int across = At<short>(pass, 0x5e);
                    const int down = At<short>(pass, 0x60);
                    {
                        volatile float slot = static_cast<float>(
                            static_cast<long double>(across) *
                            static_cast<long double>(
                                Global<float>(NFS_LOCATION_ADDRESS(kShortScale))));
                        pair[0] = slot;
                    }
                    {
                        volatile float slot = static_cast<float>(
                            static_cast<long double>(down) *
                            static_cast<long double>(
                                Global<float>(NFS_LOCATION_ADDRESS(kShortScale))));
                        pair[1] = slot;
                    }
                } else if (Global<float>(NFS_LOCATION_ADDRESS(kExtentAcross)) == 0.0f &&
                           Global<float>(NFS_LOCATION_ADDRESS(kExtentDown)) == 0.0f) {
                    pair[0] = ::nfs::CodeAt<CurveFn>(0x006bc660u)(pass, elapsed);
                    pair[1] = ::nfs::CodeAt<CurveFn>(0x006bc6a0u)(pass, elapsed);
                } else {
                    const int width = At<short>(pass, 0x44);
                    const int height = At<short>(pass, 0x46);
                    float across;
                    {
                        volatile float slot = static_cast<float>(
                            static_cast<long double>(
                                Global<float>(NFS_LOCATION_ADDRESS(kExtentAcross))) /
                            static_cast<long double>(width));
                        across = slot;
                    }
                    float down;
                    {
                        volatile float slot = static_cast<float>(
                            static_cast<long double>(
                                Global<float>(NFS_LOCATION_ADDRESS(kExtentDown))) /
                            static_cast<long double>(height));
                        down = slot;
                    }
                    pair[0] = ::nfs::CodeAt<EaseFn>(0x004fd2c0u)(
                        pass, elapsed, across, Global<float>(NFS_LOCATION_ADDRESS(kLowBound)),
                        Global<float>(NFS_LOCATION_ADDRESS(kHighBound)));
                    pair[1] = ::nfs::CodeAt<EaseFn>(0x004fd2c0u)(
                        pass, elapsed, down, Global<float>(NFS_LOCATION_ADDRESS(kLowBound)),
                        Global<float>(NFS_LOCATION_ADDRESS(kHighBound)));
                }
            }
            Global<int>(NFS_LOCATION_ADDRESS(kGateWord)) = 1;
        }
    }

    void* const current = Global<void*>(NFS_LOCATION_ADDRESS(kStage));
    if (current != nullptr && Global<int>(NFS_LOCATION_ADDRESS(kGateWord)) != 0 &&
        At<void*>(At<void*>(current, 0x44), 0xed4) != nullptr) {
        float block[16];
        ::nfs::Named<::nfs::math::Identity_4450c0Fn>(&::nfs::math::Identity_4450c0)(block);
        block[9] = pair[1];
        block[8] = pair[0];

        void* const device = At<void*>(current, 0x48);
        ::nfs::platform::render::MaterialSetMatrix(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(At<void*>(At<void*>(current, 0x44), 0xefc)), block);

        void* const again = Global<void*>(NFS_LOCATION_ADDRESS(kStage));
        void* const lately = At<void*>(again, 0x48);
        ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(lately),static_cast<::nfs::platform::render::MaterialParameter*>(At<void*>(At<void*>(again, 0x44), 0xed4)), pair);
    }

    if (At<unsigned char>(pass, 0x52) == 0) {
        Global<int>(NFS_LOCATION_ADDRESS(kGateWord)) = 0;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006c68b0, nfs::frontend::Publish_6c68b0);
NFS_DIAGNOSTIC_CODE(0x006c68b0, nfs::frontend::Publish_6c68b0);
