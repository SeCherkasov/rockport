#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/vectors/vector_constants.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include <bit>

#include "core/hook.h"
#include "game/sim/connection.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/runtime_cleanup.h"
#include "game/world/effects/world_effect_connection.h"
#include "game/world/vehicles/world_service_packet_size.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/math/transforms/transform.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::file {
}  // namespace nfs::file
namespace nfs::render {
}  // namespace nfs::render
namespace nfs::world {
}  // namespace nfs::world



// WorldEffectConn::Update, zWorld2.obj: the connection's packet places the
// effect's emitter group and, while it is audible, its sound.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Each `fstp dword` of the original rounds; the type alone does not.
inline float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}

// The component the original negates through the coprocessor (`fld`,
// `fchs`, `fstp`); the others it copies as words.
inline unsigned Negated(unsigned word) {
    return std::bit_cast<unsigned>(-std::bit_cast<float>(word));
}

// Slot 1 of the sound handle at +0x44: thiscall, no words.
using Update779460ReleaseFn = void NFS_THISCALL(void* self);
// Slot 3 of the sound handle: thiscall (position, direction, velocity,
// level), `ret 0x10`.
using Update779460MoveFn = void NFS_THISCALL(void* self,
                                             const unsigned* position,
                                             const unsigned* direction,
                                             const unsigned* velocity,
                                             float level);
// 0x00503C50 EmitterGroup::Disable, 0x00503C30 Enable: thiscall, no words.
// 0x00503BC0 SetLocalWorld, 0x00503C00 SetInheritVelocity: thiscall, one
// word, `ret 4`.
// 0x0050AF90 EmitterGroup::Update: thiscall (group, dT), `ret 4`; the step
// is passed on as the word it came in (`mov edx,[ebp+0x8]`).
// 0x00410220 UMath::Normalize: cdecl, answers the length in st(0).
using Update779460NormalizeFn = long double(unsigned* vector);
// 0x00454810 Attrib::Instance::GetAttributePointer: thiscall (instance, key,
// index), `ret 8`.
using Update779460GetFn = void* NFS_THISCALL(void* instance, unsigned key,
                                             int index);
// 0x006269B0 Attrib::DefaultDataArea: cdecl (size).
using Update779460DefaultFn = void*(unsigned size);
// 0x00768980: the effect's curve at a speed, cdecl, st(0).
using Update779460CurveFn = long double(float speed, const void* curve);
// 0x0045ED20 (point through a matrix) and 0x00738CE0 bRotateVector: cdecl
// (result, matrix, vector).
using Update779460TransformFn = void(unsigned* result, const void* matrix,
                                     const unsigned* vector);
// 0x004BA050: the distance from the view to a point, cdecl, st(0).
using Update779460DistanceFn = long double(const unsigned* point);
// 0x0076C3E0 UQuat::BuildDeltaAxis: thiscall (quaternion, from, to), `ret 8`.
using Update779460DeltaFn = void NFS_THISCALL(void* quaternion,
                                              const void* from,
                                              const unsigned* to);
// 0x00768740 VisualCullDist, 0x007685E0 AudioCullDist: thiscall on the
// effects instance, answer a pointer to the float.
using Update779460CullFn = const float* NFS_THISCALL(void* instance);
// 0x00779430: finds the sound for the parameter block, cdecl, answers it.
using Update779460FindFn = void*(void* params);

// 0x007689E0 takes the direction in ecx and the effects instance in edi
// (`mov ecx,edi` at 0x00768A4F, never written first); the caller leaves
// this+0x18 in edi from 0x0077954A and loads ecx at 0x007798BA. Stack words
// (answer's reference, matrix), cdecl, answers the reference in eax.
NFS_PASS_ECX_EDI_CDECL_R(2, void*, ChooseAudioFX_779460Call,
                         ([[maybe_unused]] void* out,
                          [[maybe_unused]] void* matrix,
                          [[maybe_unused]] const unsigned* direction,
                          [[maybe_unused]] void* instance),
                         0x007689e0u)

const float* Attribute_779460(void* instance, unsigned key, unsigned size) {
    void* value =
        ::nfs::Named<Update779460GetFn>(&::nfs::attrib::GetValuePtr)(instance, key, 0);
    if (value == nullptr) {
        value = ::nfs::Named<Update779460DefaultFn>(&::nfs::attrib::DefaultValuePtr)(size);
    }
    return static_cast<const float*>(value);
}

// The packet and the later sound parameters occupy distinct native locals.
// The matrix and sound parameters deliberately share their scratch words.
struct EffectPlacePacket {
    unsigned volatile vtable;
    unsigned position[3];
    unsigned char local;
    unsigned heading[3];
};
struct EffectSoundParameters {
    unsigned position[4];
    unsigned direction[4];
    unsigned velocity[4];
    unsigned level;
    attrib::CollectionRef reference;
    unsigned id;
    unsigned flags;
};
union EffectFrameBlock {
    unsigned words[0x12];
    EffectSoundParameters parameters;
};
static_assert(offsetof(EffectPlacePacket, local) == 0x10);
static_assert(offsetof(EffectPlacePacket, heading) == 0x14);
static_assert(sizeof(EffectPlacePacket) == 0x20);
static_assert(offsetof(EffectSoundParameters, reference) == 0x34);
static_assert(offsetof(EffectSoundParameters, id) == 0x40);
static_assert(sizeof(EffectFrameBlock) == 0x48);

}  // namespace

struct WorldEffectConnection::UpdateFrame {
    UpdateFrame(WorldEffectConnection* owner, const volatile unsigned& word)
        : connection(owner), step(word) {}
    WorldEffectConnection* connection;
    const volatile unsigned& step;
    EffectPlacePacket packet;
    alignas(16) EffectFrameBlock block;
    attrib::CollectionRef chosen;
    volatile int stage = -1;
};

// 0x00779460, 1414 bytes. WorldEffectConn::Update: services the connection
// into a local packet (vtable 0x008B5B60, position +0x4, direction +0x14,
// "local" byte +0x10); no packet parks the sound and disables the emitter
// group. Otherwise the position and heading are swizzled into game axes
// (x = z, y = -x, z = y), taken through the matrix at +0x30 when the packet
// is local, and the emitter group at +0x3C is placed and stepped while its
// level is positive and it is nearer than VisualCullDist. The sound at +0x44
// is created (0x00779430) or moved while the level is positive and it is
// nearer than AudioCullDist, else released. The matrix and the sound's
// parameter block share one local buffer, as in the original: the block
// leaves words +0xC, +0x1C and +0x2C as the matrix left them. Its own EH
// frame guards the packet and two local references. Thiscall, `ret 0x4`.
void WorldEffectConnection::ReleaseSound() {
    void* const held = sound;
    (*reinterpret_cast<Update779460ReleaseFn***>(held))[1](held);
}

void WorldEffectConnection::Update(unsigned step) { UpdateArgument(step); }

void WorldEffectConnection::UpdateArgument(const volatile unsigned& step) {
    // Only the credit is initialized: the native scratch words stay untouched.
    UpdateFrame frame(this, step);
    platform::RunWithRuntimeCleanup(UpdateMembers, UnwindUpdate, &frame);
}

void WorldEffectConnection::UpdateMembers(void* payload) {
    RunUpdate(payload);
    // Normal native returns unlink the EH frame without destroying the packet.
    static_cast<UpdateFrame*>(payload)->stage = -1;
}

void WorldEffectConnection::RunUpdate(void* payload) {
    auto& frame = *static_cast<UpdateFrame*>(payload);
    void* const self = frame.connection;
    auto* const world_effect_conn = frame.connection;
    const volatile unsigned& step = frame.step;
    auto& packet = frame.packet;
    packet.vtable = NFS_AT(rdata_008B5B60);
    packet.position[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    packet.position[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    packet.position[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    packet.local = 0;
    packet.heading[0] = packet.position[0];
    packet.heading[1] = packet.position[1];
    packet.heading[2] = packet.position[2];
    frame.stage = 0;
    if ((reinterpret_cast<::nfs::sim::SimConnection*>(self)->Service(
             reinterpret_cast<unsigned>(&packet)) & 0xffu) == 0u) {
        if (world_effect_conn->serviceUnavailable != 0) {
            return;
        }
        if (At<void*>(self, 0x44) != nullptr) {
            world_effect_conn->ReleaseSound();
            At<void*>(self, 0x44) = nullptr;
        }
        world_effect_conn->serviceUnavailable = 1;
        if (void* const group = world_effect_conn->emitter) {
            reinterpret_cast<::nfs::render::EmitterGroup*>(group)->DisableEmission();
        }
        return;
    }

    unsigned heading[3] = {packet.heading[0], packet.heading[1],
                           packet.heading[2]};
    world_effect_conn->serviceUnavailable = 0;
    const float speed =
        Narrow(::nfs::CodeAt<Update779460NormalizeFn>(0x00410220u)(heading));
    void* const effects = static_cast<unsigned char*>(self) + 0x18;
    const float emit = Narrow(::nfs::CodeAt<Update779460CurveFn>(0x00768980u)(
        speed, Attribute_779460(effects, 0xa9402c33u, 0x10)));
    const float level = Narrow(::nfs::CodeAt<Update779460CurveFn>(0x00768980u)(
        speed, Attribute_779460(effects, 0x15e6552fu, 0x10)));

    unsigned position[3] = {packet.position[2], Negated(packet.position[0]),
                            packet.position[1]};
    unsigned direction[3] = {heading[2], Negated(heading[0]), heading[1]};
    unsigned velocity[3] = {0, 0, 0};
    if (At<void*>(self, 0x34) != nullptr &&
        *Attribute_779460(effects, 0x0099cb26u, 4) > 0.0f) {
        const float inherit = *Attribute_779460(effects, 0x0099cb26u, 4);
        const float* const source = At<const float*>(self, 0x34);
        velocity[0] = std::bit_cast<unsigned>(source[0] * inherit);
        velocity[1] = std::bit_cast<unsigned>(source[1] * inherit);
        velocity[2] = std::bit_cast<unsigned>(source[2] * inherit);
    }
    if (packet.local != 0 &&world_effect_conn->reference.record != nullptr) {
        unsigned moved[4];
        unsigned turned[3];
        ::nfs::math::eMulVector3(
            moved, world_effect_conn->reference.record, position);
        ::nfs::CodeAt<Update779460TransformFn>(0x00738ce0u)(
            turned, world_effect_conn->reference.record, direction);
        position[0] = moved[0];
        position[1] = moved[1];
        position[2] = moved[2];
        direction[0] = turned[0];
        direction[1] = turned[1];
        direction[2] = turned[2];
    }
    const float distance =
        Narrow(::nfs::CodeAt<Update779460DistanceFn>(0x004ba050u)(position));

    // The emitter's world matrix, and later the sound's parameter block.
    auto& block = frame.block.words;
    if (world_effect_conn->emitter != nullptr) {
        unsigned rotation[4] = {::nfs::math::vectorConstants.identityQuaternion[0],
                                ::nfs::math::vectorConstants.identityQuaternion[1],
                                ::nfs::math::vectorConstants.identityQuaternion[2],
                                ::nfs::math::vectorConstants.identityQuaternion[3]};
        ::nfs::CodeAt<Update779460DeltaFn>(0x0076c3e0u)(
            rotation, reinterpret_cast<const void*>(NFS_AT(rdata_008B5C9C)), direction);
        ::nfs::math::QuaternionToAffine(rotation, block);
        block[0xc] = position[0];
        block[0xd] = position[1];
        block[0xe] = position[2];
        block[0xf] = 0x3f800000u;
        if (world_effect_conn->emitter != nullptr) {
            if (emit > 0.0f &&
                distance < *::nfs::CodeAt<Update779460CullFn>(0x00768740u)(
                               effects)) {
                reinterpret_cast<::nfs::render::EmitterGroup*>(world_effect_conn->emitter)->EnableEmission();
                reinterpret_cast<::nfs::render::EmitterGroup*>(world_effect_conn->emitter)->SetTransform(block);
                reinterpret_cast<::nfs::render::EmitterGroup*>(world_effect_conn->emitter)
                    ->SetInheritedVelocity(reinterpret_cast<const float*>(velocity));
                At<float>(world_effect_conn->emitter, 0x68) = emit;
                reinterpret_cast<::nfs::render::EmitterGroup*>(world_effect_conn->emitter)
                    ->Update(std::bit_cast<unsigned>(step));
            } else {
                reinterpret_cast<::nfs::render::EmitterGroup*>(world_effect_conn->emitter)->DisableEmission();
            }
        }
    }

    if (At<void*>(self, 0x44) != nullptr) {
        if (level > 0.0f &&
            distance < *Attribute_779460(effects, 0x98dba438u, 4)) {
            void* const sound = At<void*>(self, 0x44);
            (*reinterpret_cast<Update779460MoveFn***>(sound))[3](
                sound, position, direction, velocity, level);
            return;
        }
        world_effect_conn->ReleaseSound();
        At<void*>(self, 0x44) = nullptr;
        return;
    }
    if (world_effect_conn->soundUnavailable != 0) {
        return;
    }
    if (!(level > 0.0f)) {
        return;
    }
    if (!(distance <
          *::nfs::CodeAt<Update779460CullFn>(0x007685e0u)(effects))) {
        return;
    }
    // Parameter block: position +0x0, direction +0x10, velocity +0x20, level
    // +0x30, the AudioFX reference +0x34, +0x40 and +0x44 from the owner.
    block[0xd] = 0;
    block[0xe] = 0;
    block[0xf] = 0;
    block[0x0] = position[0];
    block[0x1] = position[1];
    block[0x2] = position[2];
    block[0x4] = direction[0];
    block[0x5] = direction[1];
    block[0x6] = direction[2];
    block[0x8] = velocity[0];
    block[0x9] = velocity[1];
    block[0xa] = velocity[2];
    block[0xc] = std::bit_cast<unsigned>(level);
    block[0x10] = world_effect_conn->reference.id;
    auto* const chosen = &frame.chosen;
    frame.stage = 1;
    void* const answer = ChooseAudioFX_779460Call(
        chosen, world_effect_conn->reference.record, direction, effects);
    frame.stage = 2;
    frame.block.parameters.reference.AssignFrom(
        static_cast<const attrib::CollectionRef*>(answer));
    auto* const chosenCollection =
        static_cast<const volatile attrib::CollectionRef&>(frame.chosen).collection;
    frame.stage = 1;
    if (chosenCollection != nullptr) {
        chosen->Release();
    }
    block[0x11] = world_effect_conn->soundFlags;
    void* const sound = ::nfs::CodeAt<Update779460FindFn>(0x00779430u)(block);
    At<void*>(self, 0x44) = sound;
    if (sound == nullptr) {
        world_effect_conn->soundUnavailable = 1;
    }
    auto* const parameterCollection =
        static_cast<const volatile attrib::CollectionRef&>(
            frame.block.parameters.reference).collection;
    frame.stage = 0;
    if (parameterCollection != nullptr) {
        frame.block.parameters.reference.Release();
    }
}

void WorldEffectConnection::ReleaseUpdateCredit(void* payload) {
    auto& frame = *static_cast<UpdateFrame*>(payload);
    const int stage = frame.stage;
    frame.stage = stage - 1;
    switch (stage) {
    case 2: {
        auto* const collection =
            static_cast<const volatile attrib::CollectionRef&>(frame.chosen).collection;
        if (collection != nullptr)
            frame.chosen.Release();
        break;
    }
    case 1: {
        auto* const collection =
            static_cast<const volatile attrib::CollectionRef&>(
                frame.block.parameters.reference).collection;
        if (collection != nullptr)
            frame.block.parameters.reference.Release();
        break;
    }
    case 0:
        frame.packet.vtable = NFS_AT(simulationPacketBaseDispatch);
        break;
    }
}

void WorldEffectConnection::UnwindUpdate(void* payload) {
    if (static_cast<UpdateFrame*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseUpdateCredit, UnwindUpdate, payload);
}

struct WorldEffectUpdateEntries {
    static void Update(WorldEffectConnection* connection, const volatile unsigned& step) {
        connection->UpdateArgument(step);
    }
};
// The emitter consumes the caller's step word after service and other callbacks.
__attribute__((naked)) void NFS_THISCALL Update_779460(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&WorldEffectUpdateEntries::Update));
}


unsigned WorldEffectServicePacketSize() { return sizeof(EffectPlacePacket); }
}  // namespace nfs::world

NFS_BIND_CODE(0x00779460, nfs::world::Update_779460);
NFS_DIAGNOSTIC_CODE(0x00779460, nfs::world::Update_779460);

NFS_BIND_CODE(0x007684d0, nfs::world::WorldEffectServicePacketSize);
NFS_DIAGNOSTIC_CODE(0x007684d0, nfs::world::WorldEffectServicePacketSize);
