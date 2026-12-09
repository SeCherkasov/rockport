#include "game/render/particles/xbox360_particles.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "game/render/particles/emitter_curve_data.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/shader_execution.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/device/render_state.h"
#include "game/render/device/scene_effect_settings.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/database.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/sim/cinematic_storage.h"
#include "game/time/clock.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "platform/render.h"
#include "platform/fixed_task_pool.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>

namespace nfs::math { long double RandomScaledFrom_45d9e0(float, unsigned*); }
namespace nfs::render { void* GetTextureInfo_503400(unsigned, int, int); }
namespace nfs::render::xbox360_particles {
namespace {
// Supplied XenonEffects 4.2 defaults. These are algorithm limits, not assets.
constexpr unsigned kParticleLimit = 2048, kEffectLimit = 100;
constexpr float kEmissionPeriod = 1000.0f / 60.0f;
constexpr unsigned kNextGenerationEffect = 0xfe40e637u;
constexpr unsigned kNextGenerationEmitters = 0xb0d98a89u;
struct Vec3 { float x, y, z; };
struct Vec4 { float x, y, z, w; };
struct Particle {
    Vec3 origin; unsigned colour;
    Vec3 velocity; float gravity;
    Vec3 normal;
    unsigned flags;
    std::uint16_t life;
    std::uint8_t length, width, uv[4];
    float age;
};
struct Vertex { Vec3 position; unsigned colour; float u,v; };
static_assert(sizeof(Vertex) == 24);
// A job owns a contiguous output span; draw order remains particle order.
constexpr unsigned kParticlesPerGeometryJob = 256;
constexpr unsigned kGeometryJobs =
    (kParticleLimit + kParticlesPerGeometryJob - 1) / kParticlesPerGeometryJob;
struct GeometryFlags {
    unsigned short x87 = 0;
    unsigned mxcsr = 0;
    bool needsSerial = false;
};
struct GeometryBatch {
    const Particle* source;
    Vertex* destination;
    unsigned count;
    std::array<GeometryFlags,kGeometryJobs> raised{};
};
struct Effect {
    attrib::CollectionHandle definition{};
    Vec3 position{};
    Vec4 velocity{};
    bool contrail = false;
};
struct CarState { const void* car = nullptr; bool emit = false; };
std::array<Particle, kParticleLimit> particles{};
std::array<Effect, kEffectLimit> effects{};
std::array<CarState, kEffectLimit> cars{};
unsigned particleCount = 0, effectCount = 0, randomState = 0xdeadbeefu;
float elapsedSpark = 0, elapsedContrail = 0;
bool enabled = false;
GraphicsProfile previousProfile = GraphicsProfile::PC;
std::unordered_map<void*,const void*> curveSources;
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class T> T Read(const void* base, unsigned offset = 0) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof(value));
    return value;
}
Vec3 Add(Vec3 a, Vec3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
Vec3 Scale(Vec3 v, float s) { return {v.x*s,v.y*s,v.z*s}; }
float Dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
float Length(Vec3 v) { return std::sqrt(Dot(v,v)); }
float Random(float range) { return static_cast<float>(math::RandomScaledFrom_45d9e0(range,&randomState)); }

inline long double AddOriginZ(long double product, const Particle& particle) {
    // The accepted inline loop adds this raw memory operand with FADDS.
    // Loading it separately would quiet an SNaN before the arithmetic.
    asm volatile("fadds %1" : "+t"(product) : "m"(particle.origin.z));
    return product;
}
inline long double LoadGeometryNumber(const float& source) {
    long double value;
    // These inputs were FLD operands before any arithmetic in the inline loop.
    asm volatile("flds %1" : "=t"(value) : "m"(source));
    return value;
}
inline float GeometrySnapshot(long double value) {
    float result;
    // Keep the wide value available for dependent arithmetic after FST32.
    asm volatile("fsts %0" : "=m"(result) : "t"(value) : "memory");
    return result;
}
bool OrdinaryGeometryNumber(const float& value) {
    unsigned bits;
    static_assert(sizeof(bits) == sizeof(value));
    std::memcpy(&bits,&value,sizeof(bits));
    const unsigned magnitude = bits & 0x7fffffffu;
    return magnitude == 0 ||
        (magnitude >= 0x00800000u && magnitude < 0x7f800000u);
}

// The masked worker kernel transports no float parameters and touches no
// callback, allocation, RNG or render state. Scalar fallback stays inline.
__attribute__((noinline, noipa))
bool PrepareGeometry(const Particle* source, Vertex* vertices,
                     unsigned first, unsigned last) {
    for (unsigned i=first;i<last;++i) {
        const auto& p = source[i];
        // Keep exceptional input classification on the original inline path.
        if (!OrdinaryGeometryNumber(p.age) ||
            !OrdinaryGeometryNumber(p.origin.x) ||
            !OrdinaryGeometryNumber(p.origin.y) ||
            !OrdinaryGeometryNumber(p.origin.z) ||
            !OrdinaryGeometryNumber(p.velocity.x) ||
            !OrdinaryGeometryNumber(p.velocity.y) ||
            !OrdinaryGeometryNumber(p.velocity.z) ||
            !OrdinaryGeometryNumber(p.gravity)) return false;
        const long double age = LoadGeometryNumber(p.age);
        const long double endAge = age+p.length/2048.0L;
        const long double vx = LoadGeometryNumber(p.velocity.x);
        const long double vy = LoadGeometryNumber(p.velocity.y);
        const long double vz = LoadGeometryNumber(p.velocity.z);
        const long double ox = LoadGeometryNumber(p.origin.x);
        const long double oy = LoadGeometryNumber(p.origin.y);
        const float startX = GeometrySnapshot(age*vx+ox);
        const float startY = GeometrySnapshot(age*vy+oy);
        const float endX = GeometrySnapshot(endAge*vx+ox);
        const long double endY = endAge*vy+oy;
        const long double gravity = LoadGeometryNumber(p.gravity);
        const long double startGravity = (age*gravity)*age;
        const long double startZ = startGravity+AddOriginZ(age*vz,p);
        const long double endGravity = (gravity*endAge)*endAge;
        const long double endZ = endGravity+AddOriginZ(endAge*vz,p);
        const long double width = p.width/2048.0L;
        const float endZSnapshot = GeometrySnapshot(endZ);
        const float upperEndZ = GeometrySnapshot(endZ+width);
        const long double upperStartZ = startZ+width;
        const long double u0=p.uv[0]/255.0L,v0=p.uv[1]/255.0L,
                          u1=p.uv[2]/255.0L,v1=p.uv[3]/255.0L;
        const Vertex quad[]={
            {{startX,startY,static_cast<float>(startZ)},p.colour,static_cast<float>(u0),static_cast<float>(v0)},
            {{startX,startY,static_cast<float>(upperStartZ)},p.colour,static_cast<float>(u1),static_cast<float>(v0)},
            {{endX,static_cast<float>(endY),upperEndZ},p.colour,static_cast<float>(u1),static_cast<float>(v1)},
            {{endX,static_cast<float>(endY),endZSnapshot},p.colour,static_cast<float>(u0),static_cast<float>(v1)}};
        unsigned output = i*6;
        for (unsigned j: {0u,1u,2u,0u,2u,3u}) vertices[output++]=quad[j];
        // Native finishes on V1's FSTP32. Repeated quiet output copies do not
        // change sticky flags, but this last conversion determines final C1.
        asm volatile("fstps %0" : "=m"(vertices[output-1].v)
            : "t"(v1) : "st", "memory");
        // A new FLD32 of a rounded subnormal can add DE even when all inputs
        // were ordinary. Check all four distinct corners without FP loads;
        // a rejected batch is fully overwritten by the original inline loop.
        for (unsigned j: {0u,1u,2u,5u}) {
            const auto& position = vertices[i*6+j].position;
            if (!OrdinaryGeometryNumber(position.x) ||
                !OrdinaryGeometryNumber(position.y) ||
                !OrdinaryGeometryNumber(position.z)) return false;
        }
    }
    return true;
}

void PrepareGeometryJob(void* state, unsigned job) {
    auto& batch = *static_cast<GeometryBatch*>(state);
    unsigned mxcsr;
    asm volatile("stmxcsr %0" : "=m"(mxcsr));
    mxcsr &= ~0x3fu;
    asm volatile("fnclex; ldmxcsr %0" : : "m"(mxcsr) : "memory");
    const unsigned first = job*kParticlesPerGeometryJob;
    const bool prepared = PrepareGeometry(batch.source,batch.destination,first,
        std::min(first+kParticlesPerGeometryJob,batch.count));
    auto& raised = batch.raised[job];
    asm volatile("fnstsw %0; stmxcsr %1"
        : "=m"(raised.x87), "=m"(raised.mxcsr) : : "memory");
    raised.needsSerial = !prepared;
}

void MergeGeometryFlags(const GeometryBatch& batch, unsigned jobs) {
    // Protected-mode x86 FNSTENV stores 28 bytes; its status word is at +4.
    // Use byte copies rather than an unaligned/aliased word overlay.
    struct alignas(4) Environment { std::array<unsigned char,28> bytes; } env;
    static_assert(sizeof(Environment) == 28);
    unsigned mxcsr;
    unsigned short raised = 0;
    unsigned raisedMxcsr = 0;
    for (unsigned i=0;i<jobs;++i) {
        raised |= batch.raised[i].x87 & 0x3fu;
        raisedMxcsr |= batch.raised[i].mxcsr & 0x3fu;
    }
    // FNSTENV masks CW: restore it immediately, before any other operation.
    asm volatile("fnstenv %0; fldenv %0; stmxcsr %1"
        : "=m"(env), "=m"(mxcsr) : : "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    unsigned short status;
    std::memcpy(&status,env.bytes.data()+4,sizeof(status));
    // Pure arithmetic has no comparison result. Preserve other status/TOP,
    // but take arithmetic C1 from the last logical span, as in the serial loop.
    status = static_cast<unsigned short>((status & ~0x0200u) | raised |
        (batch.raised[jobs-1].x87 & 0x0200u));
    std::memcpy(env.bytes.data()+4,&status,sizeof(status));
    mxcsr |= raisedMxcsr;
    asm volatile("fldenv %0; ldmxcsr %1"
        : : "m"(env), "m"(mxcsr) : "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
bool Active() {
    return xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360;
}
void Queue(attrib::Collection* collection, const float* matrix, Vec4 velocity, bool contrail) {
    if (!collection || !matrix || effectCount == effects.size()) return;
    if ((contrail ? elapsedContrail : elapsedSpark) < kEmissionPeriod) return;
    auto& effect = effects[effectCount++];
    effect.definition.Initialize(collection,0,nullptr);
    // ASI10009f85 and AddXenonEffect retain identity orientation plus translation.
    effect.position = {matrix[12],matrix[13],matrix[14]};
    effect.velocity = velocity;
    effect.contrail = contrail;
}
void FindImpact(Particle& p) {
    // Supplied ASI CalcCollisiontime queries in physics coordinates; life is
    // the stored uint16 here, as in the supplied binary (not age seconds).
    const float life = p.life;
    const float ray[8] = {-p.origin.y,p.origin.z,p.origin.x,1,
        -(life*p.velocity.y+p.origin.y),
        life*p.velocity.z+p.origin.z+life*life*p.gravity,
        life*p.velocity.x+p.origin.x,1};
    alignas(16) unsigned char hit[0x58]{};
    world::Construct_4048c0(hit);
    const unsigned manager[2] = {0,3};
    if (!world::WCollisionMgr::CheckSegment(const_cast<unsigned*>(manager),ray,hit,3)) return;
    const float distance = p.velocity.z*p.velocity.z -
        4*(p.origin.z-Read<float>(hit,4))*p.gravity;
    float lifeSeconds = 0;
    if (distance > 0 && p.gravity != 0) {
        const float root = std::sqrt(distance);
        lifeSeconds = (root-p.velocity.z)/(2*p.gravity);
        if (lifeSeconds < 0) lifeSeconds = (-p.velocity.z-root)/(2*p.gravity);
    }
    p.life = static_cast<std::uint16_t>(static_cast<int>(lifeSeconds*8191));
    p.flags |= 1;
    p.normal = {Read<float>(hit,0x18),-Read<float>(hit,0x10),Read<float>(hit,0x14)};
}
void Bounce(Particle& p) {
    const float t = p.life/8191.0f;
    p.origin = Add(p.origin,Scale(p.velocity,t));
    p.origin.z += p.gravity*t*t;
    Vec3 velocity = p.velocity;
    velocity.z += p.gravity*t;
    // Reflection is algebraically identical to normalize/reflect/rescale.
    p.velocity = Add(velocity,Scale(p.normal,-2*Dot(velocity,p.normal)));
    p.flags = 4;
    p.life = 8191;
    p.age = 0;
}
void Spawn(const Effect& effect, attrib::Collection* collection, float dt, float intensity) {
    if (!collection || intensity <= 0) return;
    attrib::CollectionHandle definition{};
    definition.Initialize(collection,0,nullptr);
    const auto* data = xbox360_environment::ReadProfileAttributeBase(definition);
    if (!data) { definition.Release(); return; }
    auto uvReference = Read<attrib::CollectionRef>(data,0x60);
    // Resolve on an owned copy: cached references inside external blocks stay immutable.
    uvReference.collection = nullptr;
    attrib::CollectionHandle uv{};
    uv.Initialize(uvReference.Resolve(),0,nullptr);
    uvReference.Release();
    const auto* uvData = xbox360_environment::ReadProfileAttributeBase(uv);
    if (!uvData) { uv.Release(); definition.Release(); return; }
    const Vec4 colour = Read<Vec4>(data,0x50);
    const unsigned alpha = intensity == 1 ? static_cast<unsigned>(colour.w*255) :
        static_cast<unsigned>(std::min(42.0f,intensity*42));
    const unsigned packed = (alpha<<24) | (static_cast<unsigned>(colour.x*255)<<16) |
        (static_cast<unsigned>(colour.y*255)<<8) | static_cast<unsigned>(colour.z*255);
    intensity = std::max(1.0f,intensity);
    const float baseCount = intensity*Read<float>(data,0x8c);
    float remaining = baseCount-baseCount*Read<float>(data,0x70)*100;
    const float ageStep = dt/remaining;
    float age = 0;
    while (remaining > 0 && particleCount < particles.size()) {
        remaining -= 1;
        float length = Read<float>(data,0x80)+Random(Read<float>(data,0x84));
        if (length < 0) break;
        Particle p{};
        p.length = static_cast<std::uint8_t>(std::min(255.0f,length));
        p.width = static_cast<std::uint8_t>(static_cast<int>(Read<float>(data,0x78)));
        const Vec3 delta = Read<Vec3>(data,0x10);
        const Vec3 inherit = Read<Vec3>(data,0x30);
        const Vec3 velocity = Read<Vec3>(data,0x40);
        p.velocity = {(inherit.x*effect.velocity.x+velocity.x)*(1-delta.x+2*Random(delta.x)),
            (inherit.y*effect.velocity.y+velocity.y)*(1-delta.y+2*Random(delta.y)),
            (inherit.z*effect.velocity.z+velocity.z)*(1-delta.z+2*Random(delta.z))};
        const Vec3 extent = Read<Vec3>(data,0x20), centre = Read<Vec3>(data,0);
        p.origin = Add(effect.position,{Random(extent.x)-extent.x*.5f+centre.x,
            Random(extent.y)-extent.y*.5f+centre.y,Random(extent.z)-extent.z*.5f+centre.z});
        p.origin = Add(p.origin,Scale(p.velocity,age));
        p.gravity = 2*Random(Read<float>(data,0x7c))+Read<float>(data,0x74)-Read<float>(data,0x7c);
        p.origin.z += p.gravity*age*age;
        p.age = age;
        const float life = Read<float>(data,0x6c);
        p.life = static_cast<std::uint16_t>(static_cast<int>((life-
            life*Read<float>(data,0x88))*8191));
        p.colour = packed;
        p.uv[0] = static_cast<std::uint8_t>(static_cast<int>(Read<float>(uvData,4)*255));
        p.uv[1] = static_cast<std::uint8_t>(static_cast<int>(Read<float>(uvData,12)*255));
        p.uv[2] = static_cast<std::uint8_t>(static_cast<int>(Read<float>(uvData,8)*255));
        p.uv[3] = static_cast<std::uint8_t>(static_cast<int>(Read<float>(uvData,0)*255));
        p.flags = Read<std::int8_t>(data,0x92) ? 0 : 2;
        if (!effect.contrail) FindImpact(p);
        particles[particleCount++] = p;
        age += ageStep;
    }
    uv.Release();
    definition.Release();
}
void Emit(const Effect& effect, float dt) {
    attrib::EntryCursor cursor{};
    const_cast<attrib::CollectionHandle&>(effect.definition).FindCursor(&cursor,kNextGenerationEmitters);
    float intensity = 1;
    if (effect.contrail) {
        const float speed = Length({effect.velocity.x,effect.velocity.y,effect.velocity.z});
        intensity = std::clamp(.1f+(.75f-.1f)*(speed-44)/30,.1f,.75f);
    }
    const unsigned count = cursor.Count();
    for (unsigned i=0;i<count;++i) {
        auto* source = static_cast<attrib::CollectionRef*>(cursor.ValuePointer(i));
        if (!source) continue;
        attrib::CollectionRef reference{};
        reference.CopyFrom(source);
        Spawn(effect,reference.Resolve(),dt,intensity);
        reference.Release();
    }
    cursor.Release();
}
bool RefreshGroups(GraphicsProfile previous, GraphicsProfile current) {
    auto& system = EmitterSystem::Current();
    const auto* head = reinterpret_cast<const unsigned char*>(&system.field_378);
    if (!system.field_378) return true;
    for (auto* node = static_cast<unsigned char*>(system.field_378); node != head;) {
        auto* group = reinterpret_cast<EmitterGroup*>(node);
        node = group->field_0;
        if (!group->field_70 || !group->field_1c) continue;
        const auto& handle = *static_cast<attrib::CollectionHandle*>(group->field_70);
        bool changed = xbox360_environment::ReadProfileAttributeBase(handle,previous) !=
            xbox360_environment::ReadProfileAttributeBase(handle,current);
        const void* sentinel = &group->field_8;
        Vec4 velocity{};
        bool haveVelocity = false;
        for (auto* item = reinterpret_cast<Emitter*>(group->field_8); item != sentinel;
             item = static_cast<Emitter*>(item->next)) {
            if (!haveVelocity) { velocity=Read<Vec4>(item->pad_60); haveVelocity=true; }
            if (item->field_7c) {
                const auto& data = *static_cast<attrib::CollectionHandle*>(item->field_7c);
                changed |= xbox360_environment::ReadProfileAttributeBase(data,previous) !=
                    xbox360_environment::ReadProfileAttributeBase(data,current);
            }
        }
        if (!changed) continue;
        // Profile commit is a frame boundary. Retain the group identity,
        // lifecycle/transform and inherited velocity while replacing its rows.
        group->UnloadEmitters(true);
        if (!group->CreateEmitters()) return false;
        if (haveVelocity) group->SetInheritedVelocity(&velocity.x);
    }
    return true;
}
}
void Reset() {
    for (unsigned i=0;i<effectCount;++i) effects[i].definition.Release();
    effectCount = particleCount = 0;
    elapsedSpark = elapsedContrail = 0;
    cars.fill({});
}
void ReleaseStorage() {
    Reset();
    curveSources.clear();
}
void* EmitterAttributeBase(void* handle) {
    return const_cast<unsigned char*>(xbox360_environment::ReadProfileAttributeBase(
        *static_cast<attrib::CollectionHandle*>(handle)));
}
void RefreshEmitterCurves(void* handle) {
    const void* source = EmitterAttributeBase(handle);
    auto [position,inserted] = curveSources.try_emplace(handle,source);
    const bool overlay = source != reinterpret_cast<void*>(static_cast<attrib::CollectionHandle*>(handle)->base);
    if (position->second != source || (inserted && overlay)) {
        static_cast<EmitterCurveData*>(handle)->CalculateCurveBases();
        position->second = source;
    }
}
void BeginFrame() {
    const GraphicsProfile current = xbox360_environment::ActiveGraphicsProfile();
    if (current != previousProfile) {
        Reset();
        const GraphicsProfile previous = previousProfile;
        previousProfile = current;
        if (!RefreshGroups(previous,current))
            profiles::FailGraphicsProfileRuntime(NFS_OBJ(bss_00982BDC,.field_00),
                "particle group profile reload failed");
    }
    if (!Active()) { if (enabled) Reset(); enabled = false; return; }
    enabled = true;
    const float dt = static_cast<float>(time::TickerDifference_45ce70(
        NFS_OBJ(bss_00925830),NFS_OBJ(bss_00925834,.unk_00)));
    // ASI100042f4..1000436e resets each due counter before adding frame time.
    if (elapsedSpark >= kEmissionPeriod) elapsedSpark = 0;
    if (elapsedContrail >= kEmissionPeriod) elapsedContrail = 0;
    elapsedSpark += dt;
    elapsedContrail += dt;
}
void QueueEmitter(const Emitter& emitter) {
    if (!Active() || !emitter.field_7c || !emitter.field_8c) return;
    const auto* group = static_cast<const EmitterGroup*>(emitter.field_8c);
    if (!(group->field_18&0x10)) return;
    auto& handle = *static_cast<attrib::CollectionHandle*>(emitter.field_7c);
    attrib::EntryCursor cursor{};
    handle.FindCursor(&cursor,kNextGenerationEffect);
    const unsigned count = cursor.Count();
    for (unsigned i=0;i<count;++i) {
        auto* source = static_cast<attrib::CollectionRef*>(cursor.ValuePointer(i));
        if (!source) continue;
        attrib::CollectionRef reference{};
        reference.CopyFrom(source);
        Queue(reference.Resolve(),reinterpret_cast<const float*>(emitter.field_20),
            Read<Vec4>(emitter.pad_60),false);
        reference.Release();
    }
    cursor.Release();
}
void Update(float seconds) {
    if (!Active()) return;
    unsigned alive = 0;
    for (unsigned i=0;i<particleCount;++i) {
        Particle p = particles[i];
        if (p.age+seconds <= p.life/8191.0f) p.age += seconds;
        else if (p.flags&1) Bounce(p);
        else continue;
        particles[alive++] = p;
    }
    particleCount = alive;
    for (unsigned i=0;i<effectCount;++i) {
        Emit(effects[i],seconds);
        effects[i].definition.Release();
    }
    effectCount = 0;
}
void UpdateCar(const void* car, const void* packet) {
    if (!Active()) return;
    CarState* state = nullptr;
    for (auto& item:cars) if (item.car==car) { state=&item; break; }
    if (!state) for (auto& item:cars) if (!item.car) {state=&item; item.car=car; break;}
    if (!state) return;
    state->emit = false;
    if (!packet || !(Read<unsigned>(car,0x3f8)&4)) return;
    const auto* velocity = Read<const float*>(car,0x38);
    if (!velocity) return;
    const bool cinematic = Read<void*>(reinterpret_cast<const void*>(sim::CinematicDirectorAddress())) != nullptr;
    state->emit = !cinematic && (Read<unsigned char>(packet,0x71) ||
        Length({velocity[0],velocity[1],velocity[2]})>=44);
}
void QueueCar(const void* car) {
    if (!Active()) return;
    for (const auto& state:cars) if (state.car==car && state.emit) {
        const auto* keys = xbox360_environment::XenonParticleResourceKeys();
        const float* matrix = Read<const float*>(car,0x34);
        const float* velocity = Read<const float*>(car,0x38);
        if (keys && velocity) Queue(attrib::Database::FindCollection((*keys)[0],(*keys)[1]),
            matrix,{velocity[0],velocity[1],velocity[2],velocity[3]},true);
        return;
    }
}
void ForgetCar(const void* car) { for (auto& state:cars) if (state.car==car) state={}; }
void Render(void* view) {
    if (!Active() || !particleCount || !ParticleEmissionEnabled()) return;
    const auto* keys = xbox360_environment::XenonParticleResourceKeys();
    if (!keys) return;
    void* record = ResolvePreparedProfileTexture((*keys)[2],nullptr);
    if (!record) {
        record = GetTextureInfo_503400((*keys)[2],0,0);
        if (!record || Read<unsigned>(record,0x24)!=(*keys)[2]) return;
    }
    auto* shader = ShaderRegistry::Read(17);
    if (!shader || ShaderExecution::Begin(*shader)<0) return;
    FrameMatrices::Publish(DefaultWorldTransform(),Read<int>(view,4));
    // The supplied atlas record owns additive blending/addressing. Keep its
    // metadata while selecting the private image, like other profile textures.
    CodeAt<void(void*,unsigned)>(0x006c6cc0u)(record,0);
    ShaderExecution::Commit(*shader);
    ShaderExecution::BeginPass(*shader,0);
    void* device = NFS_OBJ(bss_00982BDC,.field_00);
    const auto saved = platform::render::GetPipelineState(device);
    auto state = saved;
    state.depth.write = false;
    state.stencil.enabled = false;
    platform::render::SetPipelineState(device,state);
    for (unsigned stage=0;stage<4;++stage) platform::render::SetSamplerProperty(device,stage,
        platform::render::gpu::SamplerProperty::MipFilter,static_cast<unsigned>(platform::render::gpu::MipFilter::None));
    std::array<Vertex,kParticleLimit*6> vertices;
    unsigned count = 0;
    const unsigned population = particleCount;
    platform::FixedTaskBatch batch(population > kParticlesPerGeometryJob &&
                                  population <= kParticleLimit);
    bool prepared = false;
    if (batch) {
        prepared = batch.WithLease([&] {
            GeometryBatch geometry{particles.data(),vertices.data(),population};
            const unsigned jobs = (population+kParticlesPerGeometryJob-1)/kParticlesPerGeometryJob;
            batch.Run(jobs,PrepareGeometryJob,&geometry);
            for (unsigned i=0;i<jobs;++i)
                if (geometry.raised[i].needsSerial) return false;
            MergeGeometryFlags(geometry,jobs);
            return true;
        });
    }
    if (prepared) {
        count = population*6;
    } else {
        // Preserve the original inline arithmetic, including unmasked faults.
        for (unsigned i=0;i<particleCount;++i) {
            const auto& p = particles[i];
            const float endAge = p.age+p.length/2048.0f;
            Vec3 start = Add(p.origin,Scale(p.velocity,p.age));
            Vec3 end = Add(p.origin,Scale(p.velocity,endAge));
            start.z += p.gravity*p.age*p.age;
            end.z += p.gravity*endAge*endAge;
            Vec3 upperStart=start,upperEnd=end;
            upperStart.z += p.width/2048.0f; upperEnd.z += p.width/2048.0f;
            const float u0=p.uv[0]/255.0f,v0=p.uv[1]/255.0f,u1=p.uv[2]/255.0f,v1=p.uv[3]/255.0f;
            const Vertex quad[]={{start,p.colour,u0,v0},{upperStart,p.colour,u1,v0},
                {upperEnd,p.colour,u1,v1},{end,p.colour,u0,v1}};
            for (unsigned j: {0u,1u,2u,0u,2u,3u}) vertices[count++]=quad[j];
        }
    }
    RenderState::ForgetVertexBuffer();
    platform::render::SubmitExpandedParticleQuads(device,count/6,vertices.data());
    platform::render::SetPipelineState(device,saved);
    ShaderExecution::EndPass(*shader);
    ShaderExecution::End(*shader);
}
}
