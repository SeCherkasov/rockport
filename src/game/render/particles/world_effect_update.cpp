#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/geometry/render_pools.h"
#include "game/render/device/scene_effect_settings.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/pools/objpool.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
using attrib::CollectionHandle;
using attrib::FindCollection;
using attrib::HandleRelease;
namespace {
template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The twelve bytes of the record at +0x40, handed to 0x00504000 as a block.
// The first word moves as an integer and the two after it through the
// coprocessor, which is the record's split and not ours.
struct WeighBlock {
    unsigned word;
    float    first;
    float    second;
};

// bind.cpp: HandleBind<Bind_4fd630>.  Thiscall, three stack arguments,
// `ret 0xC`; the second argument is a Collection*, not a key.
using BindFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                              void* collection,
                                              unsigned unknown_0c,
                                              void* unknown_00);

// 0x0050C7B0 -- thiscall, two stack arguments, `ret 0x8`; the object is the
// pool at 0x009166C0, spelled out by the original rather than taken from ecx.

// 0x00503BC0 -- thiscall, one stack argument, `ret 0x4`.

// 0x005094C0 -- thiscall, no stack arguments, bare `ret`.  Not restored.

constexpr unsigned kBind = 0x004fd630u;

constexpr unsigned kEmitterGroupClass = 0xaba86e60u;
constexpr auto kSubjectPool = [] { return ::nfs::render::kEmitterGroupPool.Address(); };
constexpr auto kThresholdBias = NFS_DATA_LOCATION(sharedFloat20);   // 20.0f
constexpr unsigned kSubjectCallback = 0x004fdfd0u;

}  // namespace

// Eight-byte key/pointer pairs use the vector descriptor at +39C/+3A0/+3A4.
// Re-read it after calls: capacity belongs to the producer, while the walk
// must reject malformed spans and follow a newly published allocation.
unsigned char* EmitterSystem::WorldEffectPairAt(unsigned index) const {
    const EmitterSystem* const system = this;
    const unsigned first = reinterpret_cast<unsigned>(system->field_39c);
    const unsigned last = reinterpret_cast<unsigned>(system->field_3a0);
    const unsigned end = reinterpret_cast<unsigned>(system->field_3a4);
    if (first == 0u) {
        if (last != 0u || end != 0u) __builtin_trap();
        return nullptr;
    }
    if (last < first || end < last || ((first | last | end) & 3u) != 0u ||
        ((last - first) & 7u) != 0u || ((end - first) & 7u) != 0u ||
        end - first > 0x7ffffff8u) {
        __builtin_trap();
    }
    if (index >= (last - first) / 8u) return nullptr;
    return reinterpret_cast<unsigned char*>(first + index * 8u);
}

// 0x0050CFF0. Keep the threshold's float store before the range query,
// repeat collection lookup on admission, and release each bound handle.
void EmitterSystem::ServiceWorldEffects() {
    for (unsigned index = 0;; ++index) {
        unsigned char* const cursor = WorldEffectPairAt(index);
        if (cursor == nullptr) break;
        void* const record = *reinterpret_cast<void**>(cursor + 4);
        if (record == nullptr) __builtin_trap();
        const unsigned short kind = At<unsigned short>(record, 0x08u);
        if (kind != 0 && kind != 0x0a28u) {
            CollectionHandle handle;
            CodeAt<BindFn>(kBind)(
                &handle,
                FindCollection(kEmitterGroupClass, At<unsigned>(record, 0x00u)),
                0, nullptr);

            void* const bound = reinterpret_cast<void*>(handle.base);
            if (bound == nullptr) {
                HandleRelease(&handle);
                continue;
            }
            volatile float slot =
                At<float>(bound, 0x84u) + Global<float>(NFS_LOCATION_ADDRESS(kThresholdBias));
            const float threshold = slot;

            WeighBlock block;
            block.first = At<float>(record, 0x44u);
            block.second = At<float>(record, 0x48u);
            block.word = At<unsigned>(record, 0x40u);

            if (IsWithinRange(reinterpret_cast<const float*>(&block), threshold, 1, 0.55f) ==
                0) {
                if (void* const held = At<void*>(record, 0x0cu)) {
                    static_cast<EmitterGroup*>(held)->ReleaseResources();
                    memory::ObjPool::ReleaseObjectTo(
                        static_cast<memory::ObjPool*>(Global<void*>(NFS_LOCATION_ADDRESS(kSubjectPool))),
                        held);
                }
            } else if (At<void*>(record, 0x0cu) == nullptr &&
                       ::nfs::render::ParticleEmissionEnabled() != 0) {
                if (void* const collection = FindCollection(
                        kEmitterGroupClass, At<unsigned>(record, 0x00u))) {
                    void* const subject = EmitterSystem::Current().CreateGroup(
                        static_cast<::nfs::attrib::Collection*>(collection), 0x8000000u);
                    if (subject != nullptr) {
                        At<void*>(subject, 0x60u) = record;
                        At<unsigned>(subject,
                                     0x6cu) = CodeAddress(kSubjectCallback);
                        At<void*>(record, 0x0cu) = subject;
                        reinterpret_cast<::nfs::render::EmitterGroup*>(subject)->SetTransform(&At<float>(record, 0x10u));
                        At<unsigned>(subject, 0x18u) |= 1u;
                    }
                }
            }

            HandleRelease(&handle);
        }

    }
}

}  // namespace nfs::render

namespace nfs::attrib {
void NFS_THISCALL EmitterSystem_ServiceWorldEffects(void* self) {
    static_cast<render::EmitterSystem*>(self)->ServiceWorldEffects();
}
}
NFS_BIND_CODE(0x0050cff0, nfs::attrib::EmitterSystem_ServiceWorldEffects);
NFS_DIAGNOSTIC_CODE(0x0050cff0, nfs::attrib::EmitterSystem_ServiceWorldEffects);
