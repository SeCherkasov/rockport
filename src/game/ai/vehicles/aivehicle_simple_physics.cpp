#if defined(__x86_64__)
#include "game/ai/vehicles/simple_vehicle_physics.h"
#include "game/car/physics/rigidbody.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/vectors/vector_products.h"
#include "game/world/collision/collision_computations.h"
#include <bit>
#include <cstring>

namespace nfs::ai {
void UpdateSimpleVehiclePhysics(SimpleVehiclePhysicsState& input,float elapsed) {
    // The i686 entry still owns its borrowed 0xB4 frame and x87 callbacks.
    // Native pointers enter through live references, never old DWORD offsets.
    if(input.queries.PhysicsMode()!=2)return;
    math::WithPrecision([&]<class Real>() {
        auto& body=input.body;
        auto& state=*body.state[0];
        const float* position=state.position;
        float place[3];std::memcpy(place,position,12);
        unsigned target[3]={input.destination[0],input.destination[1],input.destination[2]};
        auto narrow=[](Real value){volatile float result=value;return result;};
        target[1]=std::bit_cast<unsigned>(narrow(Real(std::bit_cast<float>(target[1]))+1));
        float matrix[16]{};for(unsigned i=0;i<16;i+=5)matrix[i]=1;
        const Real x=Real(std::bit_cast<float>(target[0]))-position[0];
        const Real y=Real(std::bit_cast<float>(target[1]))-position[1];
        const Real z=Real(std::bit_cast<float>(target[2]))-position[2];
        float direction[3];direction[2]=narrow(z);direction[0]=narrow(x);direction[1]=narrow(y);
        math::NormaliseIntoGated(direction,direction);
        const float factor=narrow(Real(input.queries.SpeedFactor()));
        const Real wideCurrent=Real(body.Motion().Speed());
        float current=narrow(wideCurrent);
        if(wideCurrent>std::bit_cast<float>(static_cast<unsigned>(input.targetSpeed))) {
            const float limit=std::bit_cast<float>(static_cast<unsigned>(input.targetSpeed));
            const Real decreased=Real(current)-Real(elapsed)*30;
            current=narrow(decreased>limit?decreased:Real(limit));
        } else {
            const Real acceleration=Real(input.queries.Acceleration(std::bit_cast<unsigned>(current)));
            const float limit=std::bit_cast<float>(static_cast<unsigned>(input.targetSpeed));
            const Real increased=((Real(factor)*Real(.5f)+Real(.5f))*acceleration)*elapsed+current;
            current=narrow(increased<limit?increased:Real(limit));
        }
        const Real rate=Real(input.queries.SpeedLimitScale());
        const float cap=narrow((Real(factor)*Real(.25f)+Real(.75f))*rate);
        if(Real(0)>current)current=0;
        if(cap<current)current=cap;
        const float chosen=current;
        if(input.queries.Reversing())current=narrow(Real(chosen)*Real(-.5f));
        const Real step=Real(current)*elapsed;
        for(unsigned i=0;i<3;++i)place[i]=narrow(Real(direction[i])*step+place[i]);
        auto& world=input.worldPosition;
        world::FindWorldFaceAtPoint(world,input.scene.instances,position,true);
        float up[4]={0,1,0,0};bool grounded=false;
        if(!input.queries.Airborne()) {
            float normal[4]={0,1,0,0};
            if((world.field_30_bits&1u)!=0)world::PublishUprightNormal(&world,normal);
            math::PublishUnitVector_40feb0(normal,normal);
            normal[3]=0;
            const Real square=(Real(normal[2])*normal[2]+Real(normal[1])*normal[1])+Real(normal[0])*normal[0];
            if(square>0&&Real(normal[1])>=Real(std::bit_cast<float>(0x3f34fdf4u))) {
                std::memcpy(up,normal,16);grounded=true;
            }
        }
        std::memcpy(matrix+8,direction,12);
        math::NormalisedCross_41ea60(up,matrix+8,matrix);
        if(grounded) {
            std::memcpy(matrix+4,up,16);
            math::NormalisedCross_41ea60(matrix,up,matrix+8);
        } else math::NormalisedCross_41ea60(matrix+8,matrix,matrix+4);
        matrix[11]=matrix[7]=matrix[3]=0;
        float height=std::bit_cast<float>(target[1]);
        float surfaceHeight;
        if(input.queries.SurfaceHeight(surfaceHeight))height=narrow(Real(surfaceHeight)+1);
        if(!input.queries.Airborne())height=narrow(Real(world::WorldPositionHeight(world,position)));
        float extent[3];body.Motion().CopyDimensions(extent);
        float highest=0;
        if(input.queries.HasCornerHeights())for(unsigned corner=0;corner<4;++corner) {
            const Real answer=Real(input.queries.CornerHeight(corner));
            highest=narrow(Real(highest)>answer?Real(highest):answer);
        }
        place[1]=narrow((Real(extent[1])+highest)+height);
        std::memcpy(state.position,place,12);
        body.Motion().SetOrientation(matrix);
        for(unsigned i=0;i<3;++i)state.linearVelocity[i]=narrow(Real(direction[i])*current);
        state.angularRate[0]=state.angularRate[1]=state.angularRate[2]=0;
    });
}
}
#else
// AIVehicle::UpdateSimplePhysics (name from the reference map), zAI.obj.
// Its one caller is AIVehicle::Update (0x004292A0, msvc/framesteps.cpp).
//
// One invocation owns the original 0xB4 borrowed scratch interval. Its internal
// neighbours remain intact: position is followed by up, matrix by velocity and
// extents. E labels below refer to the original entry, not this block's actual
// stack address. Unborrowed state is kept outside that interval.

#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Frame words are copied with `mov` in some places and loaded with `fld`
// in others; both go through memcpy so no word has two types.
inline unsigned LoadWord422780(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

inline void StoreWord422780(void* base, unsigned offset, unsigned value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

// Offsets into the block: byte 0 is E-0xB4, E being esp at entry.
constexpr unsigned kDir = 0x24;      // E-0x90, three floats
constexpr unsigned kPlace = 0x30;    // E-0x84, three floats
constexpr unsigned kUp = 0x3c;       // E-0x78, four words
constexpr unsigned kRow0 = 0x5c;     // E-0x58, the 4x4 matrix
constexpr unsigned kRow1 = 0x6c;     // E-0x48
constexpr unsigned kRow2 = 0x7c;     // E-0x38
constexpr unsigned kRow3 = 0x8c;     // E-0x28
constexpr unsigned kVelocity = 0x9c; // E-0x18
constexpr unsigned kExtent = 0xa8;   // E-0x0C
constexpr unsigned kNormal = 0x10;   // E-0xA4, four words

constexpr unsigned kOne = 0x3f800000u;

}  // namespace

// Slots, arity from the caller's side: every push before the call is gone
// after it, and the frame depth balances to `ret 0x4` only so.
using Pointer422780Fn = void* NFS_THISCALL(void* self);
using Value422780Fn = int NFS_THISCALL(void* self);
using Flag422780Fn = unsigned char NFS_THISCALL(void* self);
using Real422780Fn = long double NFS_THISCALL(void* self);
using CornerReal422780Fn = long double NFS_THISCALL(void* self,
                                                    unsigned index);
using Vector422780Fn = void NFS_THISCALL(void* self, const void* vector);
using Fill422780Fn = void NFS_THISCALL(void* self, void* out);

// 0x0040FE20 VU0_rsqrt and 0x0040FEB0 VU0_v4scalexyz -- cdecl, two words,
// bare `ret`: the unit vector of the first written to the second.
using Unit422780Fn = float* (const void* source, void* destination);
using GatedUnit422780Fn = float* (const float* source, float* destination);
// 0x0041EA60 -- cdecl, three words, bare `ret`: the normalised cross
// product of the first two written to the third.
using Cross422780Fn = float* (const void* first, const void* second,
                           void* out);
// 0x00789190 WWorldPos::FindClosestFace -- thiscall, two words, `ret 0x8`.
using Face422780Fn = unsigned NFS_THISCALL(void* self, const void* point,
                                           int flag);
// 0x00402690 WWorldPos::UNormal -- thiscall, one word, `ret 0x4`.
using Normal422780Fn = void NFS_THISCALL(void* self, void* out);
// 0x00768200 WWorldPos::HeightAtPoint -- thiscall, one word, `ret 0x4`;
// answers on the register stack.
using Height422780Fn = long double NFS_THISCALL(void* self,
                                                const void* point);

// 0x00422780, 1485 bytes. Moves a simply simulated AI vehicle toward the
// point at +0x88. Only when slot 0x38 of the object slot 0x08 of the
// interface at +0x4C answers 2. The speed read from the body (slot 0x2C)
// is eased toward the limit at +0x84 -- down by 30 (0x00890614) per unit
// of time from above, up by slot 0x78 times (0.5 + speed * 0.5) from below
// -- and never past it; kept above zero and below (0.75 + speed * 0.25)
// times slot 0x74, halved and negated when slot 0x14 of +0xD4 says so.
// The body is moved along the unit direction to the target, set on the
// ground (slot 0x48 or the world height) plus the highest of four corner
// heights of +0xD8, oriented by the direction and the ground normal, and
// handed the velocity. thiscall, one stack word, `ret 0x4`.
struct AIVehicle::SimplePhysics {
    AIVehicle* self;
    // Raw elapsed input: every consumer is an existing x87 memory operand.
    unsigned dt;
    alignas(float) unsigned char frame[0xb4];
    volatile unsigned target[3];
    static_assert(sizeof frame == 0xb4);
    static_assert(sizeof target == 0x0c);
    static_assert(kPlace + 0x0c == kUp);
    static_assert(kRow3 + 0x10 == kVelocity);
    static_assert(kVelocity + 0x0c == kExtent);
    static_assert(kExtent + 0x0c == sizeof frame);
    void* port;
    void* vehicle;
    void* state;
    void* body;
    const void* position;
    void* world;
    unsigned char grounded;

    bool Capture();
    void AimAtTarget();
    void ChooseSpeed();
    void AdvancePosition();
    void SampleGround();
    void OrientBody();
    void SelectGroundHeight();
    void SampleCornerHeight();
    void PublishMotion();
};

__attribute__((noipa, force_align_arg_pointer))
bool AIVehicle::SimplePhysics::Capture() {
    // 0x00422786..0x004227A0.
    port = reinterpret_cast<unsigned char*>(self) + 0x4c;
    void* const mode = Slot<Pointer422780Fn>(port, 0x08)(port);
    if (Slot<Value422780Fn>(mode, 0x38)(mode) != 2) {
        return false;
    }

    // 0x004227A6..0x004227CD.
    vehicle = Slot<Pointer422780Fn>(port, 0x04)(port);
    state = Slot<Pointer422780Fn>(port, 0x08)(port);
    body = Slot<Pointer422780Fn>(vehicle, 0x54)(vehicle);
    position =
        Slot<Pointer422780Fn>(body, 0x20)(body);

    return true;
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::SimplePhysics::AimAtTarget() {
    // 0x004227CF..0x00422859: the position copied word by word, the
    // target's height lifted by 1.0, the matrix set to identity.
    StoreWord422780(frame, kPlace + 0x0, LoadWord422780(position, 0x0));
    StoreWord422780(frame, kPlace + 0x4, LoadWord422780(position, 0x4));
    StoreWord422780(frame, kPlace + 0x8, LoadWord422780(position, 0x8));
    // These three inputs are originally copied as words. Only Y is loaded
    // before constructing the identity matrix; retain X/Z payloads untouched.
    target[0] = LoadWord422780(self, 0x88);
    target[1] = LoadWord422780(self, 0x8c);
    target[2] = LoadWord422780(self, 0x90);
    asm volatile("flds %[y]\n\t"
                 "fadds %[one]\n\t"
                 "fstps %[y]"
                 : [y] "+m"(target[1])
                 : [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
                 : "st", "memory");
    for (unsigned word = 0; word < 16; ++word) {
        StoreWord422780(frame, kRow0 + word * 4u,
                        word % 5u == 0u ? kOne : 0u);
    }

    // 0x004228B0..0x004228F7: the direction to the target, made a unit
    // vector in place.
    const float* const at = static_cast<const float*>(position);
    // Original depth three: form X/Y/Z before publishing Z, X, then Y.
    asm volatile("flds %[x]\n\t"
                 "fsubs %[atX]\n\t"
                 "flds %[y]\n\t"
                 "fsubs %[atY]\n\t"
                 "flds %[z]\n\t"
                 "fsubs %[atZ]\n\t"
                 "fstps %[dirZ]\n\t"
                 "fxch %%st(1)\n\t"
                 "fstps %[dirX]\n\t"
                 "fstps %[dirY]"
                 : [dirX] "=m"(At<float>(frame, kDir)),
                   [dirY] "=m"(At<float>(frame, kDir + 4)),
                   [dirZ] "=m"(At<float>(frame, kDir + 8))
                 : [x] "m"(target[0]), [y] "m"(target[1]),
                   [z] "m"(target[2]), [atX] "m"(at[0]),
                   [atY] "m"(at[1]), [atZ] "m"(at[2])
                 : "st", "st(1)", "st(2)", "memory");
    ::nfs::Named<GatedUnit422780Fn>(&::nfs::math::NormaliseIntoGated)(
        reinterpret_cast<const float*>(frame + kDir),
        reinterpret_cast<float*>(frame + kDir));
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::SimplePhysics::ChooseSpeed() {
    // 0x00422901..0x00422999. Consume each callback's live ST0 directly;
    // these work words occupy the original E-0xA8/E-0xB0/E-0xB4 slots.
    unsigned& speedWord = At<unsigned>(frame, 0x0c);
    unsigned& currentWord = At<unsigned>(frame, 0x04);
    unsigned& workWord = At<unsigned>(frame, 0x00);
    asm volatile("fstps %[speed]"
                 : [speed] "=m"(speedWord)
                 : "t"(Slot<Real422780Fn>(port, 0xcc)(port))
                 : "st", "memory");
    unsigned short comparison;
    asm volatile("fsts %[current]\n\t"
                 "fcomps %[limit]\n\t"
                 "fnstsw %%ax"
                 : [current] "=m"(currentWord), "=a"(comparison)
                 : "t"(Slot<Real422780Fn>(body, 0x2c)(body)),
                   [limit] "m"(At<float>(self, 0x84))
                 : "st", "memory");
    if ((comparison & 0x4100u) == 0) {
        // 422929..422999: load dt first, capture the limit as a raw word,
        // subtract from the rounded current, and preserve AH,41 / JE.
        asm volatile("flds %[dt]\n\t"
                     "movl %[limit], %%eax\n\t"
                     "movl %%eax, %[work]\n\t"
                     "fmuls %[deceleration]\n\t"
                     "fsubrs %[current]\n\t"
                     "fcoms %[work]\n\t"
                     "fnstsw %%ax\n\t"
                     "testb $0x41, %%ah\n\t"
                     "jz 1f\n\t"
                     "fstp %%st(0)\n\t"
                     "flds %[work]\n\t"
                     "1: fstps %[current]"
                     : [current] "+m"(currentWord), [work] "=m"(workWord)
                     : [dt] "m"(dt), [limit] "m"(At<unsigned>(self, 0x84)),
                       [deceleration] "m"(Global<const float>(NFS_AT(rdata_00890614)))
                     : "eax", "st", "cc", "memory");
    } else {
        // 422951 PUSHes the rounded current as one untouched DWORD.
        // The local transport type expresses that raw thiscall stack word;
        // the dynamic target and its wide ST0 response are unchanged.
        using RateWord422780Fn = long double NFS_THISCALL(void* self,
                                                          unsigned value);
        asm volatile("flds %[speed]\n\t"
                     "fmuls %[half]\n\t"
                     "movl %[limit], %%eax\n\t"
                     "movl %%eax, %[work]\n\t"
                     "fadds %[half]\n\t"
                     "fmulp %%st, %%st(1)\n\t"
                     "fmuls %[dt]\n\t"
                     "fadds %[current]\n\t"
                     "fcoms %[work]\n\t"
                     "fnstsw %%ax\n\t"
                     "testb $5, %%ah\n\t"
                     "jnp 1f\n\t"
                     "fstp %%st(0)\n\t"
                     "flds %[work]\n\t"
                     "1: fstps %[current]"
                     : [current] "+m"(currentWord), [work] "=m"(workWord)
                     : "t"(Slot<RateWord422780Fn>(port, 0x78)(port, currentWord)),
                       [speed] "m"(speedWord), [dt] "m"(dt),
                       [limit] "m"(At<unsigned>(self, 0x84)),
                       [half] "m"(Global<const float>(NFS_AT(earlySharedFloatHalf)))
                     : "eax", "st", "st(1)", "cc", "memory");
    }

    // 0x0042299F..0x004229F8. The scale reply stays wide until its one
    // DWORD store. Both selections use the original FCOMP/AH tests; the
    // chosen value is stored with FST then FSTP before asking the driver.
    asm volatile("flds %[speed]\n\t"
                 "fmuls %[quarter]\n\t"
                 "fadds %[threeQuarters]\n\t"
                 "fmulp %%st, %%st(1)\n\t"
                 "fstps %[work]\n\t"
                 "flds %[zero]\n\t"
                 "fcomps %[current]\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jnz 1f\n\t"
                 "flds %[zero]\n\t"
                 "jmp 2f\n\t"
                 "1: flds %[current]\n\t"
                 "2: flds %[work]\n\t"
                 "fcomp %%st(1)\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $5, %%ah\n\t"
                 "jp 3f\n\t"
                 "fstp %%st(0)\n\t"
                 "flds %[work]\n\t"
                 "3: fsts %[work]\n\t"
                 "fstps %[current]"
                 : [current] "+m"(currentWord), [work] "=m"(workWord)
                 : "t"(Slot<Real422780Fn>(port, 0x74)(port)),
                   [speed] "m"(speedWord),
                   [quarter] "m"(Global<const float>(NFS_AT(sharedFloatQuarter))),
                   [threeQuarters] "m"(Global<const float>(NFS_AT(sharedFloatThreeQuarters))),
                   [zero] "m"(Global<const float>(NFS_AT(sharedFloatZero)))
                 : "eax", "st", "st(1)", "cc", "memory");
    void* const brake = self->field_d4;
    if (Slot<Flag422780Fn>(brake, 0x14)(brake) != 0) {
        asm volatile("flds %[chosen]\n\t"
                     "fmuls %[reverseHalf]\n\t"
                     "fstps %[moved]"
                     : [moved] "=m"(currentWord)
                     : [chosen] "m"(workWord),
                       [reverseHalf] "m"(Global<const float>(NFS_AT(sharedFloatNegativeHalf)))
                     : "st", "memory");
    }
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::SimplePhysics::AdvancePosition() {
    unsigned& currentWord = At<unsigned>(frame, 0x04);
    // 0x00422A13..0x00422A4C. Retain the wide step, load each direction
    // first, and drain the step before the next callback (original FSTP ST0).
    asm volatile("flds %[moved]\n\t"
                 "fmuls %[dt]\n\t"
                 "flds %[dirX]\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fadds %[placeX]\n\t"
                 "fstps %[placeX]\n\t"
                 "flds %[dirY]\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fadds %[placeY]\n\t"
                 "fstps %[placeY]\n\t"
                 "flds %[dirZ]\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fadds %[placeZ]\n\t"
                 "fstps %[placeZ]\n\t"
                 "fstp %%st(0)"
                 : [placeX] "+m"(At<float>(frame, kPlace)),
                   [placeY] "+m"(At<float>(frame, kPlace + 4)),
                   [placeZ] "+m"(At<float>(frame, kPlace + 8))
                 : [moved] "m"(currentWord), [dt] "m"(dt),
                   [dirX] "m"(At<float>(frame, kDir)),
                   [dirY] "m"(At<float>(frame, kDir + 4)),
                   [dirZ] "m"(At<float>(frame, kDir + 8))
                 : "st", "st(1)", "memory");
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::SimplePhysics::SampleGround() {
    // 0x00422A4E..0x00422A88.
    world = Slot<Pointer422780Fn>(vehicle, 0x4c)(vehicle);
    ::nfs::CodeAt<Face422780Fn>(0x00789190u)(world, position, 1);
    grounded = 0;
    StoreWord422780(frame, kUp + 0x0, 0u);
    StoreWord422780(frame, kUp + 0x4, kOne);
    StoreWord422780(frame, kUp + 0x8, 0u);
    StoreWord422780(frame, kUp + 0xc, 0u);

    // 0x00422A8E..0x00422B55: the ground normal becomes "up" when it is not
    // null and leans no further than 0x00891058 (0.707) from vertical.
    if (Slot<Flag422780Fn>(state, 0xc4)(state) == 0) {
        StoreWord422780(frame, kNormal + 0x0, 0u);
        StoreWord422780(frame, kNormal + 0x4, kOne);
        StoreWord422780(frame, kNormal + 0x8, 0u);
        StoreWord422780(frame, kNormal + 0xc, 0u);
        if ((At<unsigned char>(world, 0x30) & 1u) != 0) {
            ::nfs::CodeAt<Normal422780Fn>(0x00402690u)(world,
                                                       frame + kNormal);
        } else {
            StoreWord422780(frame, kNormal + 0x8, 0u);
            StoreWord422780(frame, kNormal + 0x0, 0u);
            StoreWord422780(frame, kNormal + 0x4, kOne);
        }
        ::nfs::CodeAt<Unit422780Fn>(0x0040feb0u)(frame + kNormal,
                                                 frame + kNormal);
        unsigned acceptedNormal;
        asm volatile("flds %[z]\n\t"
                     "fmuls %[z]\n\t"
                     "flds %[y]\n\t"
                     "movl $0, %[w]\n\t"
                     "fmuls %[y]\n\t"
                     "faddp %%st, %%st(1)\n\t"
                     "flds %[x]\n\t"
                     "fmuls %[x]\n\t"
                     "faddp %%st, %%st(1)\n\t"
                     "fcomps %[zero]\n\t"
                     "fnstsw %%ax\n\t"
                     "testb $0x41, %%ah\n\t"
                     "jnz 1f\n\t"
                     "flds %[y]\n\t"
                     "fcomps %[slope]\n\t"
                     "fnstsw %%ax\n\t"
                     "testb $1, %%ah\n\t"
                     "jnz 1f\n\t"
                     "movl $1, %[accepted]\n\t"
                     "jmp 2f\n\t"
                     "1: xorl %[accepted], %[accepted]\n\t"
                     "2:"
                     : [w] "=m"(At<unsigned>(frame, kNormal + 12)),
                       [accepted] "=&r"(acceptedNormal)
                     : [x] "m"(At<float>(frame, kNormal)),
                       [y] "m"(At<float>(frame, kNormal + 4)),
                       [z] "m"(At<float>(frame, kNormal + 8)),
                       [zero] "m"(Global<const float>(NFS_AT(sharedFloatZero))),
                       [slope] "m"(Global<const float>(NFS_AT(sharedFloat0p707)))
                     : "eax", "st", "st(1)", "cc", "memory");
        if (acceptedNormal != 0) {
            for (unsigned word = 0; word < 16; word += 4) {
                StoreWord422780(frame, kUp + word,
                                LoadWord422780(frame, kNormal + word));
            }
            grounded = 1;
        }
    }
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::SimplePhysics::OrientBody() {
    // 0x00422B59..0x00422C42: the matrix from the direction and "up".
    StoreWord422780(frame, kRow2 + 0x0, LoadWord422780(frame, kDir + 0x0));
    StoreWord422780(frame, kRow2 + 0x4, LoadWord422780(frame, kDir + 0x4));
    StoreWord422780(frame, kRow2 + 0x8, LoadWord422780(frame, kDir + 0x8));
    StoreWord422780(frame, kRow3 + 0x8, 0u);
    StoreWord422780(frame, kRow3 + 0x4, 0u);
    StoreWord422780(frame, kRow3 + 0x0, 0u);
    StoreWord422780(frame, kRow3 + 0xc, kOne);
    ::nfs::CodeAt<Cross422780Fn>(0x0041ea60u)(frame + kUp, frame + kRow2,
                                              frame + kRow0);
    if (grounded != 0) {
        for (unsigned word = 0; word < 16; word += 4) {
            StoreWord422780(frame, kRow1 + word,
                            LoadWord422780(frame, kUp + word));
        }
        ::nfs::CodeAt<Cross422780Fn>(0x0041ea60u)(frame + kRow0, frame + kUp,
                                                  frame + kRow2);
    } else {
        ::nfs::CodeAt<Cross422780Fn>(0x0041ea60u)(frame + kRow2,
                                                  frame + kRow0,
                                                  frame + kRow1);
    }
    StoreWord422780(frame, kRow2 + 0xc, 0u);
    StoreWord422780(frame, kRow1 + 0xc, 0u);
    StoreWord422780(frame, kRow0 + 0xc, 0u);
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::SimplePhysics::SelectGroundHeight() {
    unsigned& workWord = At<unsigned>(frame, 0x00);
    // 0x00422C42..0x00422C79. The fallback height is an integer copy of
    // target Y; each height-producing path has exactly one DWORD FSTP.
    StoreWord422780(frame, 0x00, target[1]);
    void* const surface = Slot<Pointer422780Fn>(port, 0x48)(port);
    if (surface != nullptr && At<unsigned char>(surface, 0x55) != 0) {
        asm volatile("flds %[surfaceHeight]\n\t"
                     "fadds %[one]\n\t"
                     "fstps %[height]"
                     : [height] "=m"(workWord)
                     : [surfaceHeight] "m"(At<float>(surface, 0x40)),
                       [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
                     : "st", "memory");
    }
    if (Slot<Flag422780Fn>(state, 0xc4)(state) == 0) {
        asm volatile("fstps %[height]"
                     : [height] "=m"(workWord)
                     : "t"(::nfs::CodeAt<Height422780Fn>(0x00768200u)(world, position))
                     : "st", "memory");
    }
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::SimplePhysics::SampleCornerHeight() {
    unsigned& speedWord = At<unsigned>(frame, 0x0c);
    // 0x00422C7D..0x00422CCB. Highest starts with the original raw zero
    // store before the extent callback; each corner answer stays in ST0
    // until FCOMP ST1 / AH,41 chooses and the one final DWORD store.
    StoreWord422780(frame, 0x0c, 0u);
    Slot<Fill422780Fn>(body, 0x4c)(body, frame + kExtent);
    if (self->field_d8 != nullptr) {
        for (unsigned corner = 0; corner < 4; ++corner) {
            void* const corners = self->field_d8;
            asm volatile("flds %[highest]\n\t"
                         "fcomp %%st(1)\n\t"
                         "fnstsw %%ax\n\t"
                         "testb $0x41, %%ah\n\t"
                         "jnz 1f\n\t"
                         "fstp %%st(0)\n\t"
                         "flds %[highest]\n\t"
                         "1: fstps %[highest]"
                         : [highest] "+m"(speedWord)
                         : "t"(Slot<CornerReal422780Fn>(corners, 0x64)(corners, corner))
                         : "eax", "st", "st(1)", "cc", "memory");
        }
    }
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::SimplePhysics::PublishMotion() {
    unsigned& speedWord = At<unsigned>(frame, 0x0c);
    unsigned& currentWord = At<unsigned>(frame, 0x04);
    unsigned& workWord = At<unsigned>(frame, 0x00);
    // 0x00422CCD..0x00422D3D. Extent, highest, height in that order;
    // direction is the first operand of every velocity component.
    asm volatile("flds %[extentY]\n\t"
                 "fadds %[highest]\n\t"
                 "fadds %[height]\n\t"
                 "fstps %[placeY]"
                 : [placeY] "=m"(At<float>(frame, kPlace + 4))
                 : [extentY] "m"(At<float>(frame, kExtent + 4)),
                   [highest] "m"(speedWord), [height] "m"(workWord)
                 : "st", "memory");
    Slot<Vector422780Fn>(body, 0x5c)(body, frame + kPlace);
    Slot<Vector422780Fn>(body, 0x70)(body, frame + kRow0);
    asm volatile("flds %[dirX]\n\t"
                 "fmuls %[moved]\n\t"
                 "fstps %[velocityX]\n\t"
                 "flds %[dirY]\n\t"
                 "fmuls %[moved]\n\t"
                 "fstps %[velocityY]\n\t"
                 "flds %[dirZ]\n\t"
                 "fmuls %[moved]\n\t"
                 "fstps %[velocityZ]"
                 : [velocityX] "=m"(At<float>(frame, kVelocity)),
                   [velocityY] "=m"(At<float>(frame, kVelocity + 4)),
                   [velocityZ] "=m"(At<float>(frame, kVelocity + 8))
                 : [dirX] "m"(At<float>(frame, kDir)),
                   [dirY] "m"(At<float>(frame, kDir + 4)),
                   [dirZ] "m"(At<float>(frame, kDir + 8)),
                   [moved] "m"(currentWord)
                 : "st", "memory");
    Slot<Vector422780Fn>(body, 0x60)(body, frame + kVelocity);
    Slot<Vector422780Fn>(body, 0x64)(body,
                                     &::nfs::math::ZeroVectorOperand<0>());
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL AIVehicle::UpdateSimplePhysics(AIVehicle* self, float dt) {
    SimplePhysics operation;
    operation.self = self;
    // Read the incoming word as integer bits: memcpy from the float formal
    // otherwise permits GCC to insert FLD/FSTP before the mode gate.
    asm volatile("movl %[elapsed], %[word]"
                 : [word] "=r"(operation.dt)
                 : [elapsed] "m"(dt)
                 : "memory");
    if (!operation.Capture()) return;
    operation.AimAtTarget();
    operation.ChooseSpeed();
    operation.AdvancePosition();
    operation.SampleGround();
    operation.OrientBody();
    operation.SelectGroundHeight();
    operation.SampleCornerHeight();
    operation.PublishMotion();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00422780, nfs::ai::AIVehicle::UpdateSimplePhysics);
NFS_DIAGNOSTIC_CODE(0x00422780, nfs::ai::AIVehicle::UpdateSimplePhysics);

#endif
