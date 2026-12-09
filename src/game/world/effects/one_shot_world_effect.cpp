#include "game/world/effects/one_shot_world_effect.h"
#include "core/original.h"
#include "game/world/collision/world_connection_reference.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "game/math/transforms/transform.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <bit>

namespace nfs::attrib {
struct Bind_768570;
template<class ClassBinding>
CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle*, void*, unsigned, void*);
void* ChooseAudioFX_7689e0(const float*, void*, void*, const float*);
}
namespace nfs::sweep25 { void* NFS_THISCALL DerefTwice_452410(void*); }
namespace nfs::math {
float CubicClamped(float, const void*);
long double NearestLeadingEntryDistance(const void*);
long double UMath_Normalize(float*);
void PermuteMatrixAxes(float*, const float*);
float* NFS_THISCALL Copy4Into(float*, const float*);
}
namespace nfs::world {
void* NFS_THISCALL ConstructFromBlock_762380(void*);
void NFS_THISCALL BuildDeltaAxis_76c3e0(float*, const float*, const float*);
bool NFS_THISCALL FindCursor_770c20(attrib::CollectionHandle*, attrib::EntryCursor*);
bool NFS_THISCALL FindCursor_770b90(attrib::CollectionHandle*, attrib::EntryCursor*);
unsigned Dispatch_779430(void*);

namespace {
using AliasWord = unsigned __attribute__((may_alias));
using ReleaseSound = void NFS_THISCALL(void*);

AliasWord& Word(float& value) { return *reinterpret_cast<AliasWord*>(&value); }
float Narrow(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}
template<bool Negate> unsigned ThroughX87(unsigned bits) {
    // These two position/heading components are FLD/FSTP transports in native;
    // the other components are raw MOVs, including their NaN payloads.
    if constexpr (Negate)
        asm volatile("flds %0\n\tfchs\n\tfstps %0" : "+m"(bits) : : "st");
    else
        asm volatile("flds %0\n\tfstps %0" : "+m"(bits) : : "st");
    return bits;
}
const float* Attribute(attrib::CollectionHandle& effects, unsigned key, unsigned size) {
    void* value = effects.ValuePointer(key, 0);
    return static_cast<const float*>(value ? value : attrib::DefaultValuePtr(size));
}
void CopyCurve(attrib::EntryCursor& cursor, float* curve) {
    const auto* value = static_cast<const AliasWord*>(cursor.value);
    if (!value) {
        value = static_cast<const AliasWord*>(cursor.ValuePointer(0));
        if (!value) value = static_cast<const AliasWord*>(attrib::DefaultValuePtr(0x10));
    }
    for (unsigned i = 0; i != 4; ++i) Word(curve[i]) = value[i];
}

// The accepted selector takes direction in ECX, effects in EDI, and two
// stack words. A stable helper frame keeps operand addresses valid over PUSH.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
attrib::CollectionRef* SelectAudio(const float* direction, attrib::CollectionHandle* effects,
                                   attrib::CollectionRef* result, const float* matrix) {
    attrib::CollectionRef* selected;
    asm volatile(
        "movl %[direction],%%ecx\n\tmovl %[effects],%%edi\n\t"
        "pushl %[matrix]\n\tpushl %[result]\n\t"
        "call %P[target]\n\taddl $8,%%esp\n\t"
        : "=&a"(selected)
        : [direction] "m"(direction), [effects] "m"(effects),
          [matrix] "m"(matrix), [result] "m"(result),
          [target] "i"(&attrib::ChooseAudioFX_7689e0)
        : "ecx", "edx", "edi", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return selected;
}

struct SoundRequest {
    float position[3]; unsigned unknown0c;
    float direction[3]; unsigned unknown1c;
    unsigned unknown20[4];
    float level;
    attrib::CollectionRef reference;
    unsigned worldId;
    unsigned soundKey;
};
static_assert(offsetof(SoundRequest, reference) == 0x34);
static_assert(offsetof(SoundRequest, soundKey) == 0x44);
static_assert(sizeof(SoundRequest) == 0x48);
}  // namespace

struct OneShotWorldEffect::DispatchFrame {
    explicit DispatchFrame(const OneShotEffectRequest* const volatile& cell)
        : incoming(cell), heldRequest(cell) {}
    const OneShotEffectRequest* const volatile& incoming;
    const OneShotEffectRequest* heldRequest;
    attrib::CollectionHandle effects, first, second;
    attrib::EntryCursor cursor;
    WorldConnectionReference world;
    attrib::CollectionRef selected;
    alignas(16) SoundRequest sound;
    float position[3], heading[3], direction[3], velocity[3];
    float emit, level;
    unsigned flags;
    bool beyondAudio, beyondVisual;
    volatile int credit = -1;
};

int OneShotWorldEffect::Dispatch(const OneShotEffectRequest* request) {
    return DispatchIncoming(request);
}
int OneShotWorldEffect::DispatchIncoming(const OneShotEffectRequest* const volatile& request) {
    DispatchFrame frame(request);
    platform::RunWithRuntimeCleanup(Run, ReleaseRemaining, &frame);
    return 0;
}
void OneShotWorldEffect::ReleaseOne(void* payload) {
    auto& frame = *static_cast<DispatchFrame*>(payload);
    const int credit = frame.credit;
    frame.credit = credit - 1;
    switch (credit) {
    case 6: if (frame.selected.collection) frame.selected.Release(); break;
    case 5: if (frame.sound.reference.collection) frame.sound.reference.Release(); break;
    case 4: frame.world.Destroy(); break;
    case 3: frame.cursor.Release(); break;
    case 2: frame.second.Release(); break;
    case 1: frame.first.Release(); break;
    case 0: frame.effects.Release(); break;
    }
}
void OneShotWorldEffect::ReleaseRemaining(void* payload) {
    if (static_cast<DispatchFrame*>(payload)->credit < 0) return;
    // Release one credit before calling its destructor, then retain the rest
    // even when that destructor itself unwinds.
    platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}

void OneShotWorldEffect::Run(void* payload) {
    auto& frame = *static_cast<DispatchFrame*>(payload);
    attrib::HandleBind<attrib::Bind_768570>(&frame.effects,
        frame.heldRequest->effectsCollection, 0, nullptr);
    frame.credit = 0;
    if (!frame.effects.collection) return;
    Classify(frame);
    if (!PrepareCurves(frame)) return;
    AcquireWorldMotion(frame);
    EmitVisual(frame);
    EmitSound(frame);
}
void OneShotWorldEffect::Classify(DispatchFrame& frame) {
    frame.flags = 0;
    frame.first.Initialize(static_cast<attrib::Collection*>(frame.heldRequest->firstCollection),
                           0, nullptr);
    frame.credit = 1;
    const unsigned firstClass = reinterpret_cast<unsigned>(sweep25::DerefTwice_452410(&frame.first));
    if (firstClass == 0x4a97ec8fu) frame.flags = 0x10000000u;
    else if (firstClass == 0xce70d7dbu) frame.flags = 0x20000000u;
    frame.second.Initialize(static_cast<attrib::Collection*>(frame.heldRequest->secondCollection),
                            0, nullptr);
    frame.credit = 2;
    frame.flags |= reinterpret_cast<unsigned>(sweep25::DerefTwice_452410(&frame.second)) ==
                           0xfb111fefu ? 0x01000000u : 0x02000000u;
}
bool OneShotWorldEffect::PrepareCurves(DispatchFrame& frame) {
    const auto* request = frame.heldRequest;
    Word(frame.position[0]) = ThroughX87<false>(request->position[2]);
    Word(frame.position[1]) = ThroughX87<true>(request->position[0]);
    Word(frame.position[2]) = request->position[1];
    const float distance = Narrow(math::NearestLeadingEntryDistance(frame.position));
    frame.beyondAudio = distance > *Attribute(frame.effects, 0x98dba438u, 4);
    frame.beyondVisual = distance > *Attribute(frame.effects, 0x1a2f2b1bu, 4);
    if (frame.beyondAudio && frame.beyondVisual) return false;
    float emitCurve[4] = {0, 1, 0, 0};
    float levelCurve[4] = {0, 1, 0, 0};
    frame.cursor.InitializeEmpty();
    frame.credit = 3;
    if (FindCursor_770c20(&frame.effects, &frame.cursor)) CopyCurve(frame.cursor, emitCurve);
    if (FindCursor_770b90(&frame.effects, &frame.cursor)) CopyCurve(frame.cursor, levelCurve);
    for (unsigned i = 0; i != 3; ++i) Word(frame.heading[i]) = request->heading[i];
    const float length = Narrow(math::UMath_Normalize(frame.heading));
    frame.emit = Narrow(math::CubicClamped(length, emitCurve));
    frame.level = Narrow(math::CubicClamped(length, levelCurve));
    return !(frame.emit <= 0.0f && frame.level <= 0.0f);
}
void OneShotWorldEffect::AcquireWorldMotion(DispatchFrame& frame) {
    frame.world.InitializeDirect(frame.heldRequest->worldId);
    frame.credit = 4;
    for (float& component : frame.velocity) Word(component) = 0;
    const unsigned inheritBits = *reinterpret_cast<const AliasWord*>(
        Attribute(frame.effects, 0x0099cb26u, 4));
    if (frame.world.record && std::bit_cast<float>(inheritBits) > 0.0f) {
        const float inherit = std::bit_cast<float>(inheritBits);
        const auto* source = static_cast<const float*>(frame.world.firstInterior);
        for (unsigned i = 0; i != 3; ++i)
            frame.velocity[i] = Narrow(static_cast<long double>(source[i]) * inherit);
    }
    Word(frame.direction[0]) = Word(frame.heading[2]);
    Word(frame.direction[1]) = ThroughX87<true>(Word(frame.heading[0]));
    Word(frame.direction[2]) = Word(frame.heading[1]);
}
void OneShotWorldEffect::EmitVisual(DispatchFrame& frame) {
    if (!(frame.emit > 0.0f) || frame.beyondVisual) return;
    auto* reference = reinterpret_cast<attrib::CollectionRef*>(
        const_cast<float*>(Attribute(frame.effects, 0xaba86e60u, 0xc)));
    auto* group = render::EmitterSystem::Current().CreateGroup(
        reference->Resolve(), frame.flags | 0x00400000u);
    if (!group) return;
    alignas(16) float quaternion[4], matrix[16], world[16];
    ConstructFromBlock_762380(quaternion);
    BuildDeltaAxis_76c3e0(quaternion,
        reinterpret_cast<const float*>(NFS_AT(rdata_008B5DA4)), frame.heading);
    math::QuaternionToAffine(quaternion, matrix);
    math::PermuteMatrixAxes(world, matrix);
    float row[4];
    for (unsigned i = 0; i != 3; ++i) Word(row[i]) = Word(frame.position[i]);
    Word(row[3]) = 0x3f800000u;
    math::Copy4Into(world + 12, row);
    Word(group->field_68) = std::bit_cast<unsigned>(frame.emit);
    group->MakeOneShot(1);
    group->field_18 |= 1u;
    group->SetTransform(world);
    group->SetInheritedVelocity(frame.velocity);
}
void OneShotWorldEffect::EmitSound(DispatchFrame& frame) {
    if (!(frame.level > 0.0f) || frame.beyondAudio) return;
    auto& sound = frame.sound;
    sound.reference.class_key = 0;
    sound.reference.collection_key = 0;
    sound.reference.collection = nullptr;
    for (unsigned i = 0; i != 3; ++i) {
        Word(sound.position[i]) = Word(frame.position[i]);
        Word(sound.direction[i]) = Word(frame.direction[i]);
    }
    Word(sound.level) = Word(frame.level);
    sound.worldId = frame.incoming->worldId;
    frame.credit = 5;
    auto* result = SelectAudio(frame.direction, &frame.effects, &frame.selected,
                              static_cast<const float*>(frame.world.record));
    frame.credit = 6;
    sound.reference.AssignFrom(result);
    ReleaseOne(&frame);
    sound.soundKey = frame.incoming->soundKey;
    void* voice = reinterpret_cast<void*>(Dispatch_779430(&sound));
    if (voice) (*reinterpret_cast<ReleaseSound***>(voice))[1](voice);
    ReleaseOne(&frame);
}

struct OneShotEffectEntries {
    static int Dispatch(const OneShotEffectRequest* const volatile& request) {
        return OneShotWorldEffect::DispatchIncoming(request);
    }
};
__attribute__((naked, noipa)) int DispatchOneShotWorldEffect(void*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[dispatch]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [dispatch] "i"(&OneShotEffectEntries::Dispatch)
        : "eax", "ecx", "edx", "cc", "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00786c40, nfs::world::DispatchOneShotWorldEffect);
NFS_DIAGNOSTIC_CODE(0x00786c40, nfs::world::DispatchOneShotWorldEffect);
