#include "game/render/particles/xbox360_particles.h"
#include "platform/render/materials.h"
#include "game/render/device/scene_effect_settings.h"
#include "game/render/particles/particle_renderer.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/particle.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/geometry/quad_buffers.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* eMulVector(void* result, const void* matrix, const void* vector);
using eMulVectorFn = void*(void* result, const void* matrix, const void* vector);
}
namespace nfs::render {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}
using DispatchFn = void(void*, unsigned);
using SelectFn = void NFS_THISCALL(void*, const int*);
using MakeBasisFn = void(void* basis, int value);
using MakeEntryFn = void*(void* source, int kind, int flags);
using PrepareFn = void(void* context, void* first, void* second, void* third);
using ExpandFn = void(void* source, float* second, float* first, void* tag,
                      const void* basis);
using TransformFn = void* (float* out, const void* basis, const float* vector);
using SubmitFn = void NFS_THISCALL(void* queue, void* leaf, void* third,
                                   void* fourth, int flags,
                                   const float* second, const float* first);
using ReportFn = void(int, int, int, int, int, int, int, int);

}

bool ParticleRenderer::BeginPass(void* first, void* second, int third) {
    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
    NFS_OBJ(bss_009877CC, .field_00) = 1u;
    FrameMatrices::Publish(
        DefaultWorldTransform(), At<int>(first, 0x4u));
    ::nfs::CodeAt<DispatchFn>(0x006c6cc0u)(second, 0u);
    const int parked = third;
    ::nfs::CodeAt<SelectFn>(0x006c0f80u)(&QuadBuffers::Global(),
                                         &parked);
    void* const effect = At<void*>(NFS_OBJ(bss_00982C80), 0x48u);
    ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(effect), 0u);
    return true;
}

void ParticleRenderer::EndPass() {
    auto& buffer = QuadBuffers::Global();
    const unsigned char open = buffer.locked;
    reinterpret_cast<::nfs::copy::Bss_009877CC*>(NFS_AT(bss_009877CC))->field_00 = 0;
    if (open != 0) {
        void* const object = buffer.vertices;
        if (object != nullptr) {
            ::nfs::platform::render::UnlockBuffer(object);
            buffer.locked = 0;
        }
    }
    QuadBuffers::Draw(QuadBuffers::Global());

    void* const owner = *reinterpret_cast<void**>(NFS_AT(bss_00982C80));
    void* const inner = *reinterpret_cast<void**>(
        static_cast<unsigned char*>(owner) + 0x48u);
    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(inner));

    void* const other = *reinterpret_cast<void**>(NFS_AT(bss_00982BDC));
    ::nfs::platform::render::SetPipelineProperty(other, ::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
}

void ParticleRenderer::Render(EmitterSystem& system, void* context) {
    // The next-generation buffer is independent of the baseline population.
    // Run it after every baseline exit, including an empty stock particle list.
    struct DrawProfileParticles {
        void* view;
        ~DrawProfileParticles() { xbox360_particles::Render(view); }
    } drawProfileParticles{context};
    void* const self = &system;
    auto* const emitter_system = static_cast<::nfs::render::EmitterSystem*>(self);
    if (::nfs::render::ParticleEmissionEnabled() == 0) {
        return;
    }
    if (emitter_system->field_0 <= 0) {
        return;
    }

    // The five twelve-byte buffers sit back to back in the original's frame,
    // which is where their width comes from; the basis is a full sixteen
    // words behind them.
    unsigned char basis[0x40];
    unsigned char firstSlot[0xc];
    unsigned char secondSlot[0xc];
    unsigned char thirdSlot[0xc];
    unsigned char fourthSlot[0xc];
    unsigned char fifthSlot[0xc];
    float first[4];
    float second[4];

    unsigned count = 0;
    ::nfs::CodeAt<MakeBasisFn>(0x00444fe0u)(basis, At<int>(context, 0x0));

    void* const outerHead = &emitter_system->field_378;
    void* outer = emitter_system->field_378;
    while (outer != outerHead) {
        void* const middleHead = &static_cast<::nfs::render::EmitterGroup*>(outer)->field_8;
        void* middle = static_cast<::nfs::render::EmitterGroup*>(outer)->field_8;
        while (middle != middleHead) {
            void* const leafHead = &static_cast<::nfs::render::Emitter*>(middle)->field_80;
            if (static_cast<::nfs::render::Emitter*>(middle)->field_80 != leafHead) {
                ++count;
                void* const entry = ::nfs::CodeAt<MakeEntryFn>(0x00503400u)(
                    At<void*>(xbox360_particles::EmitterAttributeBase(static_cast<::nfs::render::Emitter*>(middle)->field_7c), 0x98), 1,
                    0);
                emitter_system->field_38c = entry;
                if (entry != nullptr) {
                    int flags = 0;
                    ::nfs::CodeAt<PrepareFn>(0x006bcc00u)(context, secondSlot,
                                                   firstSlot, fifthSlot);
                    if (BeginPass(
                            context, emitter_system->field_38c, static_cast<::nfs::render::Emitter*>(middle)->field_1c) !=
                        0) {
                        void* leaf = At<void*>(leafHead, 0x0);
                        void* seen = nullptr;
                        while (leaf != leafHead) {
                            void* const owner = static_cast<::nfs::render::Emitter*>(middle)->field_7c;
                            if (owner != seen) {
                                seen = owner;
                            }
                            void* const source =
                                At<void*>(xbox360_particles::EmitterAttributeBase(owner), 0xc8);
                            const bool present = source != nullptr;
                            if (present) {
                                ::nfs::CodeAt<ExpandFn>(0x004fdfe0u)(
                                    source, second, first,
                                    &static_cast<::nfs::render::ParticlePrefix*>(leaf)->spin, basis);

                                float placed[4];
                                placed[0] = static_cast<::nfs::render::ParticlePrefix*>(leaf)->field_50;
                                placed[1] = static_cast<::nfs::render::ParticlePrefix*>(leaf)->field_54;
                                placed[2] = static_cast<::nfs::render::ParticlePrefix*>(leaf)->field_58;
                                placed[3] = 1.0f;
                                ::nfs::Named<::nfs::math::eMulVectorFn>(&::nfs::math::eMulVector)(placed, basis,
                                                                 placed);

                                // One load of the scale serves all eight
                                // products, and every product is stored
                                // narrow.
                                const long double scale = static_cast<::nfs::render::ParticlePrefix*>(leaf)->size;
                                flags |= 2;
                                second[0] = Narrow(second[0] * scale);
                                second[1] = Narrow(second[1] * scale);
                                second[2] = Narrow(second[2] * scale);
                                second[3] = Narrow(second[3] * scale);
                                first[0] = Narrow(first[0] * scale);
                                first[1] = Narrow(first[1] * scale);
                                first[2] = Narrow(first[2] * scale);
                                first[3] = Narrow(first[3] * scale);
                            }

                            TransformQuad(static_cast<ParticlePrefix*>(leaf),
                                reinterpret_cast<const float*>(secondSlot),
                                reinterpret_cast<const float*>(firstSlot),
                                reinterpret_cast<const float*>(fifthSlot),
                                reinterpret_cast<float*>(fourthSlot),
                                reinterpret_cast<float*>(thirdSlot));
                            ::nfs::CodeAt<SubmitFn>(0x006c1160u)(
                                reinterpret_cast<void*>(NFS_AT(bss_009877CC)), leaf,
                                thirdSlot, fourthSlot, flags,
                                present ? second : nullptr,
                                present ? first : nullptr);
                            leaf = static_cast<::nfs::render::ParticlePrefix*>(leaf)->next;
                        }
                    }
                    EndPass();
                }
            }
            middle = static_cast<::nfs::render::Emitter*>(middle)->next;
        }
        outer = static_cast<::nfs::render::EmitterGroup*>(outer)->field_0;
    }

    ::nfs::CodeAt<ReportFn>(0x006c6770u)(emitter_system->field_0, 0x400, static_cast<int>(count), 0x2e,
                                  EmitterSystem::Current().field_394, 0x1f4,
                                  EmitterSystem::Current().field_390, 0xc8);
}

void NFS_THISCALL EmitterSystem_Render(void* self, void* context) {
    ParticleRenderer::Render(*static_cast<EmitterSystem*>(self), context);
}
bool StartParticlePass_6ceee0(void* context, void* texture, int count) {
    return ParticleRenderer::BeginPass(context, texture, count);
}
void PlatEndParticleRender() { ParticleRenderer::EndPass(); }
}
NFS_BIND_CODE(0x00503d00, nfs::render::EmitterSystem_Render);
NFS_DIAGNOSTIC_CODE(0x00503d00, nfs::render::EmitterSystem_Render);
NFS_BIND_CODE(0x006ceee0, nfs::render::StartParticlePass_6ceee0);
NFS_DIAGNOSTIC_CODE(0x006ceee0, nfs::render::StartParticlePass_6ceee0);
NFS_BIND_CODE(0x006da2f0, nfs::render::PlatEndParticleRender);
NFS_DIAGNOSTIC_CODE(0x006da2f0, nfs::render::PlatEndParticleRender);
