#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/render/scene/vehicle_effect_scale.h"
#include "game/car/render/vehicle_wheel_frame.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/effects/skid_maker.h"
#include "game/car/legacy/tirestate.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/legacy/rawmath.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/field.h"
#include "core/x87.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
unsigned NFS_THISCALL ArrayGetCount(const Array*);
}
namespace nfs::math {
float InverseLerp_401ae0(float, float, float);
long double SineOfRadians(float);
long double TableAngleScrubbed(float, float);
void* eMulVector(void*, const void*, const void*);
void* eRotateY(void*, const void*, unsigned);
void* eRotateZ(void*, const void*, unsigned);
}
namespace nfs::sweep19 { int NFS_THISCALL EitherGlobalMatches_744c00(void*); }

namespace nfs::car {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
using AliasFloat = float __attribute__((may_alias));
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
float Value(unsigned bits) { float value; __builtin_memcpy(&value,&bits,4); return value; }
unsigned Bits(const void* cell) { unsigned value; __builtin_memcpy(&value,cell,4); return value; }
float Rounded(long double value) { volatile float slot=static_cast<float>(value); return slot; }
long double Magnitude(long double value) { return value<0.0L ? -value : value; }
const volatile AliasFloat& Step(volatile WheelFrameArguments& a) {
    return reinterpret_cast<const volatile AliasFloat&>(a.stepBits);
}
int ToAngle(long double value) {
    return math::IntegerConversion::ToInt32(value * NFS_OBJ(sharedAngleUnitsPerRadian));
}
void LoadIdentity(void* matrix) {
    auto* cells=::nfs::Opaque(static_cast<unsigned*>(matrix));
    cells[0]=0x3f800000u; cells[1]=0; cells[2]=0; cells[3]=0;
    cells[4]=0; cells[5]=0x3f800000u; cells[6]=0; cells[7]=0;
    cells[8]=0; cells[9]=0; cells[10]=0x3f800000u; cells[11]=0;
    cells[12]=0; cells[13]=0; cells[14]=0; cells[15]=0x3f800000u;
}
void PublishZero(float* output) {
    auto* words=reinterpret_cast<volatile AliasWord*>(output);
    words[0]=::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    words[1]=::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    words[2]=::nfs::math::vectorConstants.ReadZeroVectorBits(2);
}
void* Element(unsigned char* owner, unsigned head, unsigned array, unsigned index) {
    asm volatile("" : "+r"(owner) : : "memory");
    if(index<attrib::ArrayGetCount(reinterpret_cast<const attrib::Array*>(owner+array)))
        return owner+head+4u*index;
    return attrib::DefaultValuePtr(4u);
}
struct WheelEffectsPacket {
    unsigned forwardBits, lateralBits, spreadBits;
    const float* velocity;
    const void* matrix;
    unsigned stepBits;
};
static_assert(sizeof(WheelEffectsPacket) == 24);

// 746FAE..746FDC: preserve raw step/spread words in the existing RET24
// provider's packet; a float-typed call would add FLD/FST32 transports.
__attribute__((naked)) void SubmitWheelEffects(CarWheelEffects*, const WheelEffectsPacket*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "pushl %%ebx; .cfi_offset %%ebx,-12;"
        "movl 8(%%ebp),%%ecx; movl 12(%%ebp),%%ebx;"
        "pushl 20(%%ebx); pushl 16(%%ebx); pushl 12(%%ebx);"
        "pushl 8(%%ebx); pushl 4(%%ebx); pushl (%%ebx);"
        "call %P[effects]; popl %%ebx; .cfi_restore %%ebx; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [effects] "i"(&UpdateCarWheelEffects) : "memory");
}

__attribute__((noipa)) void UpdateIncoming(VehicleWheelFrame* owner,
                                          volatile WheelFrameArguments* input) {
    owner->UpdateIncoming(*input);
}
}  // namespace

struct VehicleWheelFrame::Waves {
    float firstPuff=0, secondPuff=0, thirdPuff=0;
    bool sawPuff=false, sawThird=false;
};
struct VehicleWheelFrame::Wheel {
    unsigned corner;
    WheelMatrix* pose;
    WheelMatrix* spun;
    WheelPlacement* place;
    WheelRenderState* mark;
    bool loaded;
    bool marking;
};

bool VehicleWheelFrame::EffectsAllowed(float ceiling) {
    if(*reinterpret_cast<const volatile unsigned*>(::nfs::sim::CinematicDirectorAddress())) return true;
    if(sweep19::EitherGlobalMatches_744c00(this)) return true;
    const unsigned held=activeContacts;
    if(held<requiredContacts || !held) return false;
    return !(contactSpeed>ceiling);
}

VehicleWheelFrame::Waves VehicleWheelFrame::PrepareWaves(WheelFrameInput& input) {
    PublishZero(bumpOffset);

    const float ceiling =
        Rounded(static_cast<long double>(::nfs::render::VehicleEffectScale()) *
                NFS_OBJ(sharedFloat30));

    Waves result;

    if (EffectsAllowed(ceiling)) {
        result.sawPuff = true;
        void* cell = ::nfs::attrib::GetValuePtr(
            roughnessAttribute, 0x44e52948u, 0);
        if (cell == nullptr) {
            cell = ::nfs::attrib::DefaultValuePtr(4u);
        }
        const float strength = Value(Bits(cell));
        if (input.roughness > 0.0f && strength > 0.0f) {

            long double wave = Magnitude(::nfs::math::SineOfRadians(
                Rounded(static_cast<long double>(phase) +
                        NFS_OBJ(rdata_008B4BDC, .field_00))));
            result.firstPuff = Rounded(wave * input.roughness * strength * strength *
                                NFS_OBJ(rdata_008B4BD8));

            wave = Magnitude(::nfs::math::SineOfRadians(
                Rounded(static_cast<long double>(phase) *
                        NFS_OBJ(rdata_008B4BD4))));
            result.secondPuff = Rounded(wave * input.roughness * strength * strength *
                                 NFS_OBJ(rdata_008B4BD0));

            wave = Magnitude(::nfs::math::SineOfRadians(
                Rounded((static_cast<long double>(phase) +
                         NFS_OBJ(sharedGeneralHalf)) *
                        NFS_OBJ(rdata_008B4BD4))));
            result.sawThird = true;
            result.thirdPuff = Rounded(wave * input.roughness * strength * strength *
                                NFS_OBJ(rdata_008B4BCC));
        }
    }

    return result;
}

void VehicleWheelFrame::PreparePose(Wheel& wheel, WheelFrameInput& input,
    volatile WheelFrameArguments& arguments, const Waves& waves) {
    const unsigned corner=wheel.corner;
    auto* pose=wheel.pose; auto* spun=wheel.spun;
    auto* place=wheel.place; auto* mark=wheel.mark;
    const bool loaded=wheel.loaded, marking=wheel.marking;
    LoadIdentity(pose->words);
    LoadIdentity(spun->words);

    const float bound = maximumTurn;
    long double turn =
        static_cast<long double>(input.spinRate[corner]) /
        radius[corner] * Step(arguments);
    if (!(turn < bound)) {
        turn = bound;
    }
    const float lowest = Rounded(-static_cast<long double>(bound));
    if (lowest > turn) {
        turn = lowest;
    }

    const long double wrapped = turn + mark->turn;
    mark->turn = Rounded(wrapped);
    if (wrapped >= NFS_OBJ(vehicleRenderTurnConstants, .fullTurn)) {
        mark->turn =
            Rounded(wrapped - NFS_OBJ(vehicleRenderTurnConstants, .fullTurn));
    } else if (wrapped <= NFS_OBJ(rdata_008B4BC8)) {
        mark->turn =
            Rounded(wrapped + NFS_OBJ(vehicleRenderTurnConstants, .fullTurn));
    }

    math::eRotateY(pose, pose,
                                       ToAngle(mark->turn));
    if (corner < 2u) {
        const float spin = steering[corner];
        math::eRotateZ(pose, pose, ToAngle(spin));
        math::eRotateZ(spun, spun, ToAngle(spin));
    }

    float drift = Rounded(
        static_cast<long double>(radius[corner]) -
        restingTravel[corner] +
        input.travel[corner]);

    if (waves.sawPuff && marking) {
        drift = Rounded(static_cast<long double>(drift) -
                        NFS_OBJ(sharedFloat0p12));

        float lateral =
            Rounded(::nfs::math::TableAngleScrubbed(
                        0.12f, Rounded(Magnitude(place->y))) *
                    NFS_OBJ(sharedNegativePi));
        if (place->y < 0.0f) {
            lateral = Rounded(static_cast<long double>(lateral) *
                              NFS_OBJ(earlySharedFloatNegativeOne));
        }

        long double forward =
            ::nfs::math::TableAngleScrubbed(
                0.12f, Rounded(Magnitude(place->x))) *
            NFS_OBJ(rdata_008B2B98, .field_00);
        if (place->x < 0.0f) {
            forward = forward * NFS_OBJ(earlySharedFloatNegativeOne);
        }

        bumpOffset[0] = Rounded(
            static_cast<long double>(lateral) + bumpOffset[0]);
        bumpOffset[1] =
            Rounded(forward + bumpOffset[1]);
        bumpOffset[2] =
            Rounded(static_cast<long double>(bumpOffset[2]) -
                    NFS_OBJ(earlySharedFloat0p03));
    }

    if (corner >= 2u && loaded && waves.sawThird) {
        const float reach = input.forwardSlip[corner];
        long double ramp;
        if (reach > 0.0f) {
            ramp = ::nfs::math::InverseLerp_401ae0(reach, 1.0f, 5.0f);
        } else {
            ramp = ::nfs::math::InverseLerp_401ae0(
                Rounded(-static_cast<long double>(reach)), 5.0f, 20.0f);
        }

        const float held = rearOffset[2];
        const long double swept =
            static_cast<long double>(waves.secondPuff) * ramp;
        rearOffset[1] = Rounded(swept);
        const long double lifted =
            ::nfs::Sine(swept * NFS_OBJ(sharedUnitAndBaseInterface, .unity)) *
            placement[0].x;
        rearOffset[2] = Rounded(lifted > held ? lifted : held);

        rearOffset[0] =
            Rounded(static_cast<long double>(waves.firstPuff) * ramp);
        const long double lean = ::nfs::math::SineOfRadians(
            Rounded(ramp * waves.thirdPuff));
        drift = Rounded(
            lean * (static_cast<long double>(placement[0].x) -
                    place->x) +
            drift);
    }

    const unsigned alongBits = Bits(&place->x);
    const unsigned acrossBits = Bits(&place->y);
    const float height = place->z;
    spun->words[12] = alongBits;
    spun->words[13] = acrossBits;
    // A word, not a typed field: the address of this very slot goes to
    // the transform below as a float pointer.
    pose->words[12] = alongBits;
    reinterpret_cast<AliasFloat*>(spun->words)[14] = Rounded(
        static_cast<long double>(reinterpret_cast<AliasFloat*>(spun->words)[14]) + height + drift);
    pose->words[13] = acrossBits;
    reinterpret_cast<AliasFloat*>(pose->words)[14] = Rounded(
        static_cast<long double>(reinterpret_cast<AliasFloat*>(pose->words)[14]) + height + drift);

}

void VehicleWheelFrame::UpdateContact(Wheel& wheel, WheelFrameInput& input,
    bool settled, WheelRenderInfo* marks) {
    const unsigned corner=wheel.corner;
    auto* pose=wheel.pose; auto* mark=wheel.mark;
    const bool marking=wheel.marking;
    const unsigned bit=1u<<corner;
    if (settled) {
        marks->marked[corner] = static_cast<unsigned char>(
            (input.markingMask & bit) != 0u ? 1 : 0);
    }

    ::nfs::math::eMulVector(&mark->current[0],
                                            &world,
                                            reinterpret_cast<const float*>(pose->words+12));
    ::nfs::car::UpdateCarWheelContact(
        mark->Effects(), collider,
        ((weatherFlags >> 3) & 1u) != 0u, marking);

}

void VehicleWheelFrame::UpdateTrails(Wheel& wheel, WheelFrameInput& input,
    volatile WheelFrameArguments& arguments, bool settled) {
    const unsigned corner=wheel.corner;
    auto* pose=wheel.pose; auto* mark=wheel.mark;
    const bool loaded=wheel.loaded;
    const unsigned pair=corner>>1;
    if (!loaded || !settled) {
        ::nfs::world::SkidMaker::StopSkid(&mark->stripEmitter);
    } else {
        long double lateral =
            Magnitude(static_cast<long double>(
                          input.lateralSlip[corner]) *
                      NFS_OBJ(sharedFloat0p05)) -
            NFS_OBJ(earlySharedFloat0p1);
        if (!(lateral > 0.0f)) {
            lateral = 0.0f;
        }
        long double forward =
            Magnitude(static_cast<long double>(
                          input.forwardSlip[corner]) *
                      NFS_OBJ(sharedFloat0p2)) -
            NFS_OBJ(earlySharedFloat0p1);
        if (!(forward > 0.0f)) {
            forward = 0.0f;
        }

        const long double root = ::nfs::math::SquareRootRaw(
            Rounded(forward * forward + lateral * lateral));
        const float strength = Rounded(root);
        if (!(root > 0.0f)) {
            ::nfs::world::SkidMaker::StopSkid(&mark->stripEmitter);
        } else {
            alignas(16) float span[4];
            unsigned char* const owner = wheelAttributes;
            span[0] =
                Rounded(static_cast<long double>(mark->current[0]) -
                        mark->previous[0]);
            span[1] =
                Rounded(static_cast<long double>(mark->current[1]) -
                        mark->previous[1]);
            span[2] =
                Rounded(static_cast<long double>(mark->current[2]) -
                        mark->previous[2]);
            span[3] =
                Rounded(static_cast<long double>(mark->current[3]) -
                        mark->previous[3]);
            const float width =
                Value(Bits(Element(owner, 0xdcu, 0xd4u, corner)));
            TireState::EmitGroundStrip(
                reinterpret_cast<TireState*>(mark), strength, span, pose, &world, width);
        }

        unsigned char* owner = wheelAttributes;
        const unsigned depth = Bits(Element(owner, 0xccu, 0xc4u, pair));
        owner = wheelAttributes;
        void* const rate = Element(owner, 0x98u, 0x90u, pair);
        WheelEffectsPacket packet;
        packet.stepBits = arguments.stepBits;
        packet.velocity = velocity;
        packet.matrix = &world;
        const long double lateralWide = static_cast<long double>(Value(Bits(rate))) *
                                         input.lateralSlip[corner];
        packet.spreadBits = arguments.spreadBits;
        const float lateralSample = Rounded(lateralWide);
        packet.lateralBits = Bits(&lateralSample);
        const float forwardSample = Rounded(static_cast<long double>(Value(depth)) *
                                       input.forwardSlip[corner]);
        packet.forwardBits = Bits(&forwardSample);
        SubmitWheelEffects(mark->Effects(), &packet);
    }

}

void VehicleWheelFrame::CommitHistory(WheelRenderState& value) {
    auto* mark=&value;
    // Words, not typed fields: the same two slots are read as floats at
    // the top of the next turn.
    *reinterpret_cast<AliasWord*>(&mark->previous[0]) = Bits(&mark->current[0]);
    mark->previous[1] = mark->current[1];
    mark->previous[2] = mark->current[2];
    *reinterpret_cast<AliasWord*>(&mark->previous[3]) = Bits(&mark->current[3]);
}

void VehicleWheelFrame::UpdateIncoming(volatile WheelFrameArguments& arguments) {
    auto* input=arguments.frame;
    asm volatile("" : "+r"(input) : : "memory");
    const Waves waves=PrepareWaves(*input);
    PublishZero(rearOffset);
    static_cast<void>(sweep19::EitherGlobalMatches_744c00(this));
    const bool settled=EffectsAllowed(NFS_OBJ(carRenderReachAndLodThreshold, .value));
    WheelRenderInfo* const marks=renderInfo;
    for(unsigned corner=0;corner<4;++corner) {
        const unsigned bit=1u<<corner;
        Wheel wheel{corner,&pose[corner],&spun[corner],&placement[corner],wheels[corner],
            (input->loadedMask&bit)!=0, (input->markingMask&bit)!=0};
        PreparePose(wheel,*input,arguments,waves);
        UpdateContact(wheel,*input,settled,marks);
        UpdateTrails(wheel,*input,arguments,settled);
        CommitHistory(*wheel.mark);
    }
}

__attribute__((naked)) void NFS_THISCALL UpdateVehicleWheelFrame(
    VehicleWheelFrame*, float, float, WheelFrameInput*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[update]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $12"
        : : [update] "i"(&UpdateIncoming) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00746750,nfs::car::UpdateVehicleWheelFrame);
NFS_DIAGNOSTIC_CODE(0x00746750,nfs::car::UpdateVehicleWheelFrame);
