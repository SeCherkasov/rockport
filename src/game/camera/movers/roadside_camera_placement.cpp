#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/camera/original_data/camera_mover_slots.h"
#include "core/original_data/shared/view_state_publication_gate.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/vectors/vector_constants.h"
#include "game/camera/movers/roadside_camera_mover.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/preserve.h"
#include "game/camera/legacy/probe.h"
#include "game/math/legacy/rawmath.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::math {
long double Distance3(const float*,const float*);
float* MultiplyAdd3IntoFirst(float*,const float*,const float*,float);
unsigned RandomBelow(unsigned);
}
namespace nfs::sweep13 {
void* NFS_THISCALL Constructor_77b9e0(void*);
void NFS_THISCALL Destructor_76e220(void*);
}
namespace nfs::sweep04 {
void NFS_THISCALL WRoadNav_SetCookieTrail(void*,unsigned char);
}
namespace nfs::world {
bool AnyWithin_4744b0(const void*);
void NFS_THISCALL WRoadNav_IncNavPosition(void*,float,const float*,float);
}
namespace nfs::camera {
bool TestById_474560(int);
// Accepted unchanged register-only ground snap: point ESI, profile EDI.
NFS_PASS_ESI_EDI_CDECL_R(0,void,SettlePoint,
    ([[maybe_unused]] float* point,[[maybe_unused]] int profile),0x0046b590u)
namespace {
template<class T> T& At(void* base,unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base)+offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline long double Wide(float value) {return value;}
inline float Round(long double value) {volatile float result=value;return result;}

using RawCoordinate = unsigned __attribute__((may_alias));
volatile RawCoordinate& CoordinateWord(float* point,unsigned index) {
    return reinterpret_cast<volatile RawCoordinate*>(point)[index];
}
const volatile RawCoordinate& CoordinateWord(const float* point,unsigned index) {
    return reinterpret_cast<const volatile RawCoordinate*>(point)[index];
}
// Native probe preparation copies words, without loading them into x87.
void CopyProbeWords(float* probe,const float* point) {
    const unsigned y=CoordinateWord(point,1);
    const unsigned z=CoordinateWord(point,2);
    const unsigned x=CoordinateWord(point,0);
    CoordinateWord(probe,1)=y;
    CoordinateWord(probe,2)=z;
    CoordinateWord(probe,0)=x;
    CoordinateWord(probe,3)=0x3f800000u;
}
// Native474A25/474BFE: Distance's packet is pending when the raw X/Z
// words are published. The score is rounded before the second packet cleanup.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void MeasureRoadPoint(float* point,float* spot,const float* near,float* score) {
    asm volatile(
        "flds (%%ebx)\n\t"
        "movl 0x8(%%ebx),%%eax\n\t"
        "movl 0x4(%%ebx),%%ecx\n\t"
        "fchs\n\t"
        "fstps 0x4(%%esi)\n\t"
        "pushl %%esi\n\t"
        "pushl $" NFS_ASM_AT(roadsideCameraLastEye, +0x0, 0x009110b0) "\n\t"
        "movl %%eax,(%%esi)\n\t"
        "movl %%ecx,0x8(%%esi)\n\t"
        "call %c[distance]\n\t"
        "fcomps " NFS_ASM_AT(rdata_008945E6, +0x0, 0x008945e6) "+6\n\t"
        "addl $8,%%esp\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\t"
        "jne 1f\n\t"
        "pushl %%esi\n\t"
        "pushl %%edi\n\t"
        "call %c[distance]\n\t"
        "movl %[score],%%ecx\n\t"
        "fstps (%%ecx)\n\t"
        "addl $8,%%esp\n\t"
        "1:"
        : : "b"(point),"S"(spot),"D"(near),[score]"m"(score),
          [distance]"i"(&math::Distance3)
        : "eax","ecx","edx","cc","memory","st");
}
// Native474C46/474D77: retain the four-word MultiplyAdd packet through
// raw XYZ reads, FCHS, and the first point FSTP; clean only at474C79/474DAA.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void BuildSidePoint(float* spot,const float* far,const float* side,float* point,unsigned scale) {
    asm volatile(
        "pushl %[scale]\n\t"
        "pushl %%edi\n\t"
        "pushl %%esi\n\t"
        "pushl %%ebx\n\t"
        "call %c[scaleAdd]\n\t"
        "flds 0x4(%%ebx)\n\t"
        "movl 0x8(%%ebx),%%edx\n\t"
        "fchs\n\t"
        "movl (%%ebx),%%eax\n\t"
        "movl %[point],%%ecx\n\t"
        "fstps (%%ecx)\n\t"
        "addl $16,%%esp\n\t"
        "movl %%edx,0x4(%%ecx)\n\t"
        "movl %%eax,0x8(%%ecx)"
        : : "b"(spot),"S"(far),"D"(side),[point]"m"(point),[scale]"m"(scale),
          [scaleAdd]"i"(&math::MultiplyAdd3IntoFirst)
        : "eax","ecx","edx","cc","memory","st");
}
constexpr auto kLastEye = NFS_DATA_LOCATION(roadsideCameraLastEye);
void AlongRoad(unsigned char* nav, unsigned far, int kind,
                      float* point) {
    const long double dz =
        Wide(At<float>(nav, far + 8)) - At<float>(nav, 0xa0);
    const long double dx = Wide(At<float>(nav, far)) - At<float>(nav, 0x98);
    const float squared = Round(dx * dx + dz * dz);
    const float length =
        Round(math::SquareRootRaw(squared));
    // 0x00894604 holds 0.9f and 0x0089481C holds 10.0f: past ten the
    // fraction shrinks so that the step stays nine long.
    long double fraction = NFS_OBJ(rdata_00894604, .field_00);
    if (length > NFS_OBJ(sharedCameraAndMathFloat10)) {
        fraction = Wide(NFS_OBJ(sharedCameraAndMathFloat10)) / length *
                   NFS_OBJ(rdata_00894604, .field_00);
    }
    point[0] = Round((Wide(At<float>(nav, far)) - At<float>(nav, 0x98)) *
                         fraction +
                     At<float>(nav, 0x98));
    point[1] = Round((Wide(At<float>(nav, far + 4)) - At<float>(nav, 0x9c)) *
                         fraction +
                     At<float>(nav, 0x9c));
    point[2] = Round((Wide(At<float>(nav, far + 8)) - At<float>(nav, 0xa0)) *
                         fraction +
                     At<float>(nav, 0xa0));
    SettlePoint(point, kind);
}

// Whether the spot is passed over: 0x004689E0 answers yes both towards the
// target (`here`) and towards where the target will be a tenth of a second
// on (`soon`), or yes to the first alone when the kind is 2. The point goes
// in with 1.0 as its fourth word, rebuilt before each question.
bool PassedOver(RoadsideCameraMover* self, const float* point, const float* here,
                 const float* soon) {
    float probe[4];
    CopyProbeWords(probe,point);
    if (!Probe_4689e0(probe, here)) {
        return false;
    }
    CopyProbeWords(probe,point);
    if (Probe_4689e0(probe, soon)) {
        return true;
    }
    return self->profile == 2;
}

// The game's point in the world's axes: (-y, z, x).
void FromWorld(float* out, const float* point) {
    out[0] = -point[1];
    out[1] = point[2];
    out[2] = point[0];
}

}
struct alignas(16) RoadsideCameraMover::Placement {
    unsigned char nav[0x2ec];
    RoadsideCameraMover* self;
    volatile int navCredit;
    float nearTime,farTime;
    float here[4],soon[4];
    float nearAhead[3],farAhead[3],heading[3];
    float spots[4][3],scores[4],point[3];
    float soonGame[3],temporaryScalar;
};
void RoadsideCameraMover::PlaceEye() {
    // Native here/soon fourth words and untouched navigator bytes stay uninitialised.
    Placement state;
    state.self=this;
    state.navCredit=-1;
    platform::RunWithRuntimeCleanup(PlaceBody,UnwindPlacement,&state);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void RoadsideCameraMover::PlaceBody(void* payload) {
    auto& state=*static_cast<Placement*>(payload);
    RoadsideCameraMover* const self=state.self;
    sweep13::Constructor_77b9e0(state.nav);
    void* nav=state.nav;
    // Native474612 PUSH1 precedes arm47461B; the accepted trail callee RET4.
    asm volatile("pushl $1\n\tmovl $0,%[credit]\n\tcall %c[trail]"
        : "+c"(nav),[credit]"=m"(state.navCredit)
        : [trail]"i"(&sweep04::WRoadNav_SetCookieTrail)
        : "eax","edx","cc","memory");
    At<unsigned>(state.nav,0x78)=2;
    self->SelectProfile();
    self->PredictTarget(state);
    self->ScoreRoadCandidates(state);
    self->ScoreSideCandidates(state);
    self->ChooseEye(state);
    self->FinishSelection();
    self->PublishPlacementRenderer();
}
void RoadsideCameraMover::UnwindPlacement(void* payload) {
    auto& state=*static_cast<Placement*>(payload);
    if(state.navCredit==0) {
        state.navCredit=-1;
        sweep13::Destructor_76e220(state.nav);
    }
}
void RoadsideCameraMover::SelectProfile() {
    auto& forced = static_cast<volatile unsigned char&>(CurrentDriveCameraState().forcedRoadsideProfile);
    if(forced!=0) {forced=0;profile=2;}
    else if(TestById_474560(recordIndex)&&world::AnyWithin_4744b0(target)) profile=1;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void RoadsideCameraMover::PredictTarget(Placement& state) {
    static_assert(offsetof(Placement,nav)==0);
    static_assert(offsetof(Placement,nearTime)==0x2f4);
    static_assert(offsetof(Placement,here)==0x2fc);
    static_assert(offsetof(Placement,soon)==0x30c);
    static_assert(offsetof(Placement,nearAhead)==0x31c);
    static_assert(offsetof(Placement,farAhead)==0x328);
    static_assert(offsetof(Placement,heading)==0x334);
    static_assert(offsetof(Placement,spots)==0x340);
    static_assert(offsetof(Placement,scores)==0x370);
    static_assert(offsetof(Placement,soonGame)==0x38c);
    static_assert(offsetof(Placement,temporaryScalar)==0x398);
    // Native near/far caps and axis conversion retain twelve pending words
    // across three MultiplyAdd calls, then the navigator's four-word packet.
    asm volatile(".intel_syntax noprefix\n\t"
        "L47467d%=:\n\t"
        "mov    edx,DWORD PTR [esi+0xd4]\n\t"
        "L474683%=:\n\t"
        "fld    DWORD PTR [edx*4+" NFS_ASM_AT(rdata_00894714, +0x0, 0x00894714) "]\n\t"
        "L47468a%=:\n\t"
        "mov    ecx,DWORD PTR [esi+0xa0]\n\t"
        "L474690%=:\n\t"
        "fstp   DWORD PTR [ebx+0x2f4]\n\t"
        "L474694%=:\n\t"
        "mov    DWORD PTR [ebx+0x2f8],0x3fc00000\n\t"
        "L47469c%=:\n\t"
        "fld    DWORD PTR [ecx+0x10]\n\t"
        "L47469f%=:\n\t"
        "fld    DWORD PTR [ebx+0x2f4]\n\t"
        "L4746a3%=:\n\t"
        "fmul   st,st(1)\n\t"
        "L4746a5%=:\n\t"
        "fcomp  DWORD PTR [" NFS_ASM_AT(sharedFloat150, +0x0, 0x008910bc) "]\n\t"
        "L4746ab%=:\n\t"
        "fnstsw ax\n\t"
        "L4746ad%=:\n\t"
        "fstp   st(0)\n\t"
        "L4746af%=:\n\t"
        "test   ah,0x41\n\t"
        "L4746b2%=:\n\t"
        "jne    L4746c5%=\n\t"
        "L4746b4%=:\n\t"
        "fld    DWORD PTR [ecx+0x10]\n\t"
        "L4746b7%=:\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(sharedFloat150, +0x0, 0x008910bc) "]\n\t"
        "L4746bd%=:\n\t"
        "fdiv   st,st(1)\n\t"
        "L4746bf%=:\n\t"
        "fstp   DWORD PTR [ebx+0x2f4]\n\t"
        "L4746c3%=:\n\t"
        "fstp   st(0)\n\t"
        "L4746c5%=:\n\t"
        "fld    DWORD PTR [ecx+0x10]\n\t"
        "L4746c8%=:\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(earlySharedFloat1p5, +0x0, 0x00890d44) "]\n\t"
        "L4746ce%=:\n\t"
        "fmul   st,st(1)\n\t"
        "L4746d0%=:\n\t"
        "fcomp  DWORD PTR [" NFS_ASM_AT(sharedFloat150, +0x0, 0x008910bc) "]\n\t"
        "L4746d6%=:\n\t"
        "fnstsw ax\n\t"
        "L4746d8%=:\n\t"
        "fstp   st(0)\n\t"
        "L4746da%=:\n\t"
        "test   ah,0x41\n\t"
        "L4746dd%=:\n\t"
        "jne    L4746f0%=\n\t"
        "L4746df%=:\n\t"
        "fld    DWORD PTR [ecx+0x10]\n\t"
        "L4746e2%=:\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(sharedFloat150, +0x0, 0x008910bc) "]\n\t"
        "L4746e8%=:\n\t"
        "fdiv   st,st(1)\n\t"
        "L4746ea%=:\n\t"
        "fstp   DWORD PTR [ebx+0x2f8]\n\t"
        "L4746ee%=:\n\t"
        "fstp   st(0)\n\t"
        "L4746f0%=:\n\t"
        "push   0x3dcccccd\n\t"
        "L4746f5%=:\n\t"
        "push   ecx\n\t"
        "L4746f6%=:\n\t"
        "add    ecx,0x20\n\t"
        "L4746f9%=:\n\t"
        "push   ecx\n\t"
        "L4746fa%=:\n\t"
        "lea    eax,[ebx+0x38c]\n\t"
        "L474701%=:\n\t"
        "push   eax\n\t"
        "L474702%=:\n\t"
        "call %c[scaleAdd]\n\t"
        "L474707%=:\n\t"
        "fld    DWORD PTR [ebx+0x390]\n\t"
        "L47470e%=:\n\t"
        "mov    ecx,DWORD PTR [ebx+0x394]\n\t"
        "L474715%=:\n\t"
        "fchs\n\t"
        "L474717%=:\n\t"
        "mov    eax,DWORD PTR [esi+0xa0]\n\t"
        "L47471d%=:\n\t"
        "fstp   DWORD PTR [ebx+0x30c]\n\t"
        "L474724%=:\n\t"
        "mov    edx,DWORD PTR [ebx+0x38c]\n\t"
        "L47472b%=:\n\t"
        "mov    DWORD PTR [ebx+0x310],ecx\n\t"
        "L474732%=:\n\t"
        "mov    ecx,DWORD PTR [ebx+0x2f4]\n\t"
        "L474736%=:\n\t"
        "push   ecx\n\t"
        "L474737%=:\n\t"
        "push   eax\n\t"
        "L474738%=:\n\t"
        "add    eax,0x20\n\t"
        "L47473b%=:\n\t"
        "mov    DWORD PTR [ebx+0x314],edx\n\t"
        "L474742%=:\n\t"
        "push   eax\n\t"
        "L474743%=:\n\t"
        "lea    edx,[ebx+0x31c]\n\t"
        "L47474a%=:\n\t"
        "push   edx\n\t"
        "L47474b%=:\n\t"
        "call %c[scaleAdd]\n\t"
        "L474750%=:\n\t"
        "mov    ecx,DWORD PTR [ebx+0x320]\n\t"
        "L474757%=:\n\t"
        "mov    eax,DWORD PTR [ebx+0x31c]\n\t"
        "L47475e%=:\n\t"
        "mov    edx,DWORD PTR [ebx+0x324]\n\t"
        "L474765%=:\n\t"
        "mov    DWORD PTR [ebx+0x344],ecx\n\t"
        "L47476c%=:\n\t"
        "mov    DWORD PTR [ebx+0x350],ecx\n\t"
        "L474773%=:\n\t"
        "mov    ecx,DWORD PTR [ebx+0x2f8]\n\t"
        "L474777%=:\n\t"
        "mov    DWORD PTR [ebx+0x340],eax\n\t"
        "L47477e%=:\n\t"
        "mov    DWORD PTR [ebx+0x34c],eax\n\t"
        "L474785%=:\n\t"
        "mov    eax,DWORD PTR [esi+0xa0]\n\t"
        "L47478b%=:\n\t"
        "push   ecx\n\t"
        "L47478c%=:\n\t"
        "push   eax\n\t"
        "L47478d%=:\n\t"
        "add    eax,0x20\n\t"
        "L474790%=:\n\t"
        "mov    DWORD PTR [ebx+0x348],edx\n\t"
        "L474797%=:\n\t"
        "mov    DWORD PTR [ebx+0x354],edx\n\t"
        "L47479e%=:\n\t"
        "push   eax\n\t"
        "L47479f%=:\n\t"
        "lea    edx,[ebx+0x328]\n\t"
        "L4747a6%=:\n\t"
        "push   edx\n\t"
        "L4747a7%=:\n\t"
        "call %c[scaleAdd]\n\t"
        "L4747ac%=:\n\t"
        "mov    eax,DWORD PTR [ebx+0x328]\n\t"
        "L4747b3%=:\n\t"
        "mov    ecx,DWORD PTR [ebx+0x32c]\n\t"
        "L4747ba%=:\n\t"
        "mov    edx,DWORD PTR [ebx+0x330]\n\t"
        "L4747c1%=:\n\t"
        "mov    DWORD PTR [ebx+0x358],eax\n\t"
        "L4747c8%=:\n\t"
        "mov    DWORD PTR [ebx+0x364],eax\n\t"
        "L4747cf%=:\n\t"
        "mov    eax,DWORD PTR [esi+0xa0]\n\t"
        "L4747d5%=:\n\t"
        "mov    DWORD PTR [ebx+0x360],edx\n\t"
        "L4747dc%=:\n\t"
        "mov    DWORD PTR [ebx+0x36c],edx\n\t"
        "L4747e3%=:\n\t"
        "mov    DWORD PTR [ebx+0x35c],ecx\n\t"
        "L4747ea%=:\n\t"
        "mov    DWORD PTR [ebx+0x368],ecx\n\t"
        "L4747f1%=:\n\t"
        "fld    DWORD PTR [eax+0x24]\n\t"
        "L4747f4%=:\n\t"
        "mov    ecx,DWORD PTR [eax+0x20]\n\t"
        "L4747f7%=:\n\t"
        "fchs\n\t"
        "L4747f9%=:\n\t"
        "fld    DWORD PTR [eax+0x28]\n\t"
        "L4747fc%=:\n\t"
        "mov    edx,ecx\n\t"
        "L4747fe%=:\n\t"
        "fxch   st(1)\n\t"
        "L474800%=:\n\t"
        "mov    DWORD PTR [ebx+0x304],edx\n\t"
        "L474807%=:\n\t"
        "fstp   DWORD PTR [ebx+0x2fc]\n\t"
        "L47480e%=:\n\t"
        "add    esp,0x30\n\t"
        "L474811%=:\n\t"
        "push   0x3f800000\n\t"
        "L474816%=:\n\t"
        "fstp   DWORD PTR [ebx+0x300]\n\t"
        "L47481d%=:\n\t"
        "mov    DWORD PTR [ebx+0x398],ecx\n\t"
        "L474821%=:\n\t"
        "fld    DWORD PTR [eax+0x54]\n\t"
        "L474824%=:\n\t"
        "push   0x1\n\t"
        "L474826%=:\n\t"
        "fchs\n\t"
        "L474828%=:\n\t"
        "lea    edx,[ebx+0x334]\n\t"
        "L47482f%=:\n\t"
        "fld    DWORD PTR [eax+0x58]\n\t"
        "L474832%=:\n\t"
        "mov    eax,DWORD PTR [eax+0x50]\n\t"
        "L474835%=:\n\t"
        "fxch   st(1)\n\t"
        "L474837%=:\n\t"
        "mov    ecx,eax\n\t"
        "L474839%=:\n\t"
        "fstp   DWORD PTR [ebx+0x334]\n\t"
        "L474840%=:\n\t"
        "mov    DWORD PTR [ebx+0x398],eax\n\t"
        "L474844%=:\n\t"
        "mov    DWORD PTR [ebx+0x370],0x0\n\t"
        "L47484c%=:\n\t"
        "fstp   DWORD PTR [ebx+0x338]\n\t"
        "L474853%=:\n\t"
        "mov    DWORD PTR [ebx+0x37c],0x0\n\t"
        "L47485b%=:\n\t"
        "mov    DWORD PTR [ebx+0x378],0x0\n\t"
        "L474863%=:\n\t"
        "mov    DWORD PTR [ebx+0x374],0x0\n\t"
        "L47486b%=:\n\t"
        "mov    DWORD PTR [ebx+0x33c],ecx\n\t"
        "L474872%=:\n\t"
        "push   edx\n\t"
        "L474873%=:\n\t"
        "lea    eax,[ebx+0x2fc]\n\t"
        "L47487a%=:\n\t"
        "push   eax\n\t"
        "L47487b%=:\n\t"
        "lea    ecx,[ebx+0x0]\n\t"
        "L474882%=:\n\t"
        "call %c[place]\n\t"
        ".att_syntax prefix"
        : : "S"(this),"b"(&state),[scaleAdd]"i"(&math::MultiplyAdd3IntoFirst),
          [place]"i"(&::nfs::world::WRoadNav::InitializeAtPoint)
        : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)");
}
void RoadsideCameraMover::ScoreRoadCandidates(Placement& state) {
    if(At<unsigned char>(state.nav,0x50)==0) return;
    void* const moving=target;
    world::WRoadNav_IncNavPosition(state.nav,Wide(At<float>(moving,0x10))*state.nearTime,
        ::nfs::math::vectorConstants.zeroVector,0.0f);
    AlongRoad(state.nav,0xa4,profile,state.point);
    if(!PassedOver(this,state.point,state.here,state.soon)) {
        MeasureRoadPoint(state.point,state.spots[0],state.nearAhead,&state.scores[0]);
    }
    AlongRoad(state.nav,0xb0,profile,state.point);
    if(!PassedOver(this,state.point,state.here,state.soon)) {
        MeasureRoadPoint(state.point,state.spots[1],state.nearAhead,&state.scores[1]);
    }
}
void RoadsideCameraMover::ScoreSideCandidates(Placement& state) {
    const float* const last=reinterpret_cast<const float*>(NFS_LOCATION_ADDRESS(kLastEye));
    void* rightTarget=target;
    BuildSidePoint(state.spots[2],state.farAhead,&At<float>(rightTarget,0x60),state.point,0x40800000);
    SettlePoint(state.point,3);
    CoordinateWord(state.spots[2],2)=CoordinateWord(state.point,1);
    if(!PassedOver(this,state.point,state.here,state.soon)&&
       math::Distance3(last,state.spots[2])>NFS_OBJ(rdata_008945E6,.field_06))
        state.scores[2]=Round(math::Distance3(state.farAhead,state.spots[2])*NFS_OBJ(earlySharedFloat0p1));
    void* leftTarget=target;
    BuildSidePoint(state.spots[3],state.farAhead,&At<float>(leftTarget,0x60),state.point,0xc0800000);
    SettlePoint(state.point,3);
    CoordinateWord(state.spots[3],2)=CoordinateWord(state.point,1);
    if(!PassedOver(this,state.point,state.here,state.soon)&&
       math::Distance3(last,state.spots[3])>NFS_OBJ(rdata_008945E6,.field_06))
        state.scores[3]=Round(math::Distance3(state.farAhead,state.spots[3])*NFS_OBJ(earlySharedFloat0p1));
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void RoadsideCameraMover::ChooseEye(Placement& state) {
    const float* scores=state.scores;
    const float zero=NFS_OBJ(sharedFloatZero);
    if(scores[0]>zero||scores[1]>zero||scores[2]>zero||scores[3]>zero) {
        const float* chosen;
        if(Wide(scores[3])+scores[1]<Wide(scores[2])+scores[0])
            chosen=scores[0]>scores[2]?state.spots[0]:state.spots[2];
        else chosen=scores[1]>scores[3]?state.spots[1]:state.spots[3];
        // Native474F8A..474FDD loads all three raw words before publishing XYZ.
        const unsigned x=CoordinateWord(chosen,0);
        const unsigned y=CoordinateWord(chosen,1);
        const unsigned z=CoordinateWord(chosen,2);
        CoordinateWord(eye,0)=x;
        CoordinateWord(eye,1)=y;
        CoordinateWord(eye,2)=z;
    } else {
        unsigned heldRawZ;
        // Native474F15 captures target before pending2 and eyeZ FSTP.
        asm volatile(".intel_syntax noprefix\n\t"
            "mov eax,DWORD PTR [ebx+0x1c]\n\t"
            "fld DWORD PTR [eax+0x40]\n\t"
            "mov edx,DWORD PTR [eax+0x48]\n\t"
            "fld DWORD PTR [eax+0x44]\n\t"
            "add eax,0x40\n\t"
            "lea esi,[ebx+0x80]\n\t"
            "fxch st(1)\n\t"
            "fstp DWORD PTR [esi]\n\t"
            "mov eax,edx\n\t"
            "mov DWORD PTR [esi+0x8],eax\n\t"
            "fstp DWORD PTR [esi+0x4]\n\t"
            "mov ecx,DWORD PTR [ebx+0xa0]\n\t"
            "fld DWORD PTR [ebx+0x88]\n\t"
            "add ecx,0x20\n\t"
            "fadd DWORD PTR [" NFS_ASM_AT(earlySharedFloatTwo, +0x0, 0x00890d3c) "]\n\t"
            "push ecx\n\t"
            "push esi\n\t"
            "mov ecx,ebx\n\t"
            "fstp DWORD PTR [ebx+0x88]\n\t"
            "mov DWORD PTR [edi],edx\n\t"
            "call %c[probe]\n\t"
            "test al,al\n\t"
            "je 1f\n\t"
            "fld DWORD PTR [ebx+0x88]\n\t"
            "fsub DWORD PTR [" NFS_ASM_AT(earlySharedFloatTwo, +0x0, 0x00890d3c) "]\n\t"
            "fstp DWORD PTR [ebx+0x88]\n\t"
            "1:\n\t.att_syntax prefix"
            : : "b"(this),"D"(&heldRawZ),[probe]"i"(&ProbeFlipped_468a90)
            : "eax","ecx","edx","esi","cc","memory","st","st(1)");
    }
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void RoadsideCameraMover::FinishSelection() {
    float* eyeWords=eye;
    asm volatile(".intel_syntax noprefix\n\t"
        "sub esp,0x4\n\t"
        "L474fe0%=:\n\t"
        "fld    DWORD PTR [ebx+0x88]\n\t"
        "L474fe6%=:\n\t"
        "push   0x13\n\t"
        "L474fe8%=:\n\t"
        "fadd   DWORD PTR [" NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "]\n\t"
        "L474fee%=:\n\t"
        "fstp   DWORD PTR [ebx+0x88]\n\t"
        "L474ff4%=:\n\t"
        "mov    edx,DWORD PTR [esi+0x8]\n\t"
        "L474ff7%=:\n\t"
        "fld    DWORD PTR [esi]\n\t"
        "L474ff9%=:\n\t"
        "mov    eax,edx\n\t"
        "L474ffb%=:\n\t"
        "fld    DWORD PTR [esi+0x4]\n\t"
        "L474ffe%=:\n\t"
        "mov    [" NFS_ASM_AT(roadsideCameraLastEye, +0x0, 0x009110b0) "+0x8],eax\n\t"
        "L475003%=:\n\t"
        "fxch   st(1)\n\t"
        "L475005%=:\n\t"
        "mov    DWORD PTR [esp+0x4],edx\n\t"
        "L475009%=:\n\t"
        "fstp   DWORD PTR [" NFS_ASM_AT(roadsideCameraLastEye, +0x0, 0x009110b0) "]\n\t"
        "L47500f%=:\n\t"
        "fstp   DWORD PTR [" NFS_ASM_AT(roadsideCameraLastEye, +0x0, 0x009110b0) "+0x4]\n\t"
        "L475015%=:\n\t"
        "mov    DWORD PTR [ebx+0xc8],0x3ed70a3d\n\t"
        "L47501f%=:\n\t"
        "mov    WORD PTR [ebx+0xce],0x1\n\t"
        "L475028%=:\n\t"
        "call %c[random]\n\t"
        "L47502d%=:\n\t"
        "mov    esi,eax\n\t"
        "L47502f%=:\n\t"
        "mov    edi,0x2\n\t"
        "L475034%=:\n\t"
        "add    esi,0x1a\n\t"
        "L475037%=:\n\t"
        "push   edi\n\t"
        "L475038%=:\n\t"
        "mov    DWORD PTR [esp+0x8],esi\n\t"
        "L47503c%=:\n\t"
        "call %c[random]\n\t"
        "L475041%=:\n\t"
        "add    esp,0x8\n\t"
        "L475044%=:\n\t"
        "test   eax,eax\n\t"
        "L475046%=:\n\t"
        "je     L47504e%=\n\t"
        "L475048%=:\n\t"
        "neg    esi\n\t"
        "L47504a%=:\n\t"
        "mov    DWORD PTR [esp],esi\n\t"
        "L47504e%=:\n\t"
        "fild   DWORD PTR [esp]\n\t"
        "L475052%=:\n\t"
        "fst    DWORD PTR [ebx+0xa4]\n\t"
        "L475058%=:\n\t"
        "fld    DWORD PTR [ebx+0xac]\n\t"
        "L47505e%=:\n\t"
        "fxch   st(1)\n\t"
        "L475060%=:\n\t"
        "fucompp\n\t"
        "L475062%=:\n\t"
        "fnstsw ax\n\t"
        "L475064%=:\n\t"
        "test   ah,0x44\n\t"
        "L475067%=:\n\t"
        "jnp    L475070%=\n\t"
        "L475069%=:\n\t"
        "mov    WORD PTR [ebx+0xcc],di\n\t"
        "L475070%=:\n\t"
        "fld    DWORD PTR [ebx+0xa4]\n\t"
        "L475076%=:\n\t"
        "xor    ecx,ecx\n\t"
        "L475078%=:\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "L47507e%=:\n\t"
        "mov    DWORD PTR [ebx+0xac],ecx\n\t"
        "L475084%=:\n\t"
        "fucompp\n\t"
        "L475086%=:\n\t"
        "fnstsw ax\n\t"
        "L475088%=:\n\t"
        "test   ah,0x44\n\t"
        "L47508b%=:\n\t"
        "jnp    L475094%=\n\t"
        "L47508d%=:\n\t"
        "mov    WORD PTR [ebx+0xcc],di\n\t"
        "L475094%=:\n\t"
        "add esp,0x4\n\t"
        ".att_syntax prefix"
        : "+S"(eyeWords) : "b"(this),[random]"i"(&math::RandomBelow)
        : "eax","ecx","edx","edi","cc","memory","st","st(1)","st(2)");
}
void RoadsideCameraMover::PublishPlacementRenderer() {
    if(flags!=0) return;
    const unsigned firstQuiet=*reinterpret_cast<const volatile unsigned*>(NFS_AT(viewStatePublicationGate));
    void* const firstRig=renderer;
    if(firstQuiet==0) At<volatile unsigned>(firstRig,0xb4)=0;
    const unsigned secondQuiet=*reinterpret_cast<const volatile unsigned*>(NFS_AT(viewStatePublicationGate));
    void* const secondRig=renderer;
    if(secondQuiet==0) At<volatile unsigned>(secondRig,0xb8)=0;
}
void NFS_THISCALL PlaceRoadsideCameraEye(void* self) {static_cast<RoadsideCameraMover*>(self)->PlaceEye();}
}
NFS_BIND_CODE(0x004745e0,nfs::camera::PlaceRoadsideCameraEye);
NFS_DIAGNOSTIC_CODE(0x004745e0,nfs::camera::PlaceRoadsideCameraEye);
