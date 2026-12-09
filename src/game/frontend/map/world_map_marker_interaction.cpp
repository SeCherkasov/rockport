#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/map/world_map_screen.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* NFS_THISCALL PairOut_6515d0(void*, void*);
template<unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPairFrom(void*, const float*);
}
namespace nfs::frontend {
void ElementCentre_524ee0(void*, float*, float*);
void ElementOrigin_514fd0(void*, float*, float*);
void ElementFarCorner_515140(void*, float*, float*);
void PlaceElementCentre_525050(void*, float, float);
bool NFS_THISCALL ClampToBox_51fac0(void*, float*, float*);

namespace {
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
volatile WorldMapScreen* View(WorldMapScreen* self) { return self; }
template<class T> void Scratch(T& value) {
    // The original callback output words have no initial value. This compiler
    // memory boundary defines opaque scratch without inventing zero contents.
    asm volatile("" : "=m"(value));
}
const float& Zero() { return NFS_OBJ(sharedFloatZero); }
const float& One() { return NFS_OBJ(sharedUnitAndBaseInterface, .unity); }
const float& Half() { return NFS_OBJ(sharedGeneralHalf); }
const float& HorizontalMargin() { return NFS_OBJ(rdata_00899E70, .field_00); }
const float& TopMargin() { return NFS_OBJ(rdata_00899E68, .field_00); }
const float& BottomMargin() { return NFS_OBJ(rdata_0089C408); }
typedef float FloatWord __attribute__((may_alias));
typedef unsigned Word __attribute__((may_alias));
struct Pair { float value[2]; };
struct DragFrame { Pair placed, point, shift, standing, far, denominator; };
struct CursorFrame { float scale; Pair point, placed, centre, measure; };
struct PlacementFrame { Pair output, point, centre, target, measure; };
static_assert(sizeof(Pair)==8);
static_assert(offsetof(DragFrame,point)==8 && offsetof(DragFrame,denominator)==40);
static_assert(offsetof(PlacementFrame,measure)==32);
static_assert(offsetof(CursorFrame,point)==4 && offsetof(CursorFrame,placed)==12);
static_assert(offsetof(CursorFrame,centre)==20 && offsetof(CursorFrame,measure)==28);
// These values have already passed through their native F32 cells. Preserve
// their bits across the existing three-word cdecl placement boundary.
void __attribute__((naked,noipa)) PlaceMarkerWords(void*, unsigned, unsigned) {
    asm volatile("jmp %c0" : : "i"(&PlaceElementCentre_525050));
}
void ZeroPair(Pair& pair) {
    asm volatile("movl $0, %0\n\tmovl $0, %1" : "=m"(pair.value[0]), "=m"(pair.value[1]));
}
bool IsZero(const volatile float& value) {
    unsigned char result;
    asm volatile("flds %[zero]\n\tflds %[value]\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\tsetnp %[result]"
        : [result] "=qm"(result) : [zero] "m"(Zero()), [value] "m"(value)
        : "eax", "cc", "st", "st(1)");
    return result != 0;
}
void ReciprocalOrOne(const float& denominator, volatile float& output) {
    asm volatile("flds %[zero]\n\tflds %[denominator]\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\tjp 1f\n\tmovl $0x3f800000, %[output]\n\tjmp 2f\n"
                 "1:\tflds %[one]\n\tfdivs %[denominator]\n\tfstps %[output]\n2:"
        : [output] "=m"(output)
        : [denominator] "m"(denominator), [zero] "m"(Zero()), [one] "m"(One())
        : "eax", "cc", "st", "st(1)", "memory");
}
void AddStep(const float& centre, const volatile float& step, float& output) {
    asm volatile("flds %1\n\tfadds %2\n\tfstps %0"
        : "=m"(output) : "m"(centre), "m"(step) : "st", "memory");
}
void SubtractHalf(Pair& pair) {
    asm volatile("flds %0\n\tfsubs %2\n\tfstps %0\n\tflds %1\n\tfsubs %2\n\tfstps %1"
        : "+m"(pair.value[0]), "+m"(pair.value[1]) : "m"(Half()) : "st", "memory");
}
bool EdgeDistance(const float& placed, const volatile float& edge,
                  const float& margin, bool farEdge, float& shift) {
    unsigned char outside;
    if (farEdge) {
        asm volatile("flds %[edge]\n\tfsubs %[margin]\n\tflds %[placed]\n\tfcomp %%st(1)\n\t"
                     "fnstsw %%ax\n\ttestb $0x41, %%ah\n\tsetz %[outside]\n\tjne 1f\n\t"
                     "flds %[placed]\n\tfsub %%st(1), %%st\n\tfstps %[shift]\n1:\tfstp %%st"
            : [outside] "=qm"(outside), [shift] "+m"(shift)
            : [edge] "m"(edge), [margin] "m"(margin), [placed] "m"(placed)
            : "eax", "cc", "st", "st(1)", "memory");
    } else {
        asm volatile("flds %[edge]\n\tfadds %[margin]\n\tflds %[placed]\n\tfcomp %%st(1)\n\t"
                     "fnstsw %%ax\n\ttestb $5, %%ah\n\tsetnp %[outside]\n\tjp 1f\n\t"
                     "fsubs %[placed]\n\tfstps %[shift]\n\tjmp 2f\n1:\tfstp %%st\n2:"
            : [outside] "=qm"(outside), [shift] "+m"(shift)
            : [edge] "m"(edge), [margin] "m"(margin), [placed] "m"(placed)
            : "eax", "cc", "st", "st(1)", "memory");
    }
    return outside != 0;
}
void DivideStep(const volatile float& step, const volatile float& span, float& shift) {
    asm volatile("flds %1\n\tfdivs %2\n\tfstps %0"
        : "=m"(shift) : "m"(step), "m"(span) : "st", "memory");
}
unsigned char* ClampDragTarget(WorldMapScreen* self, DragFrame& frame,
                               volatile float& originalAcross) {
    unsigned char* streamer;
    // 53082D..5308DA: the upper bound overwrites the ORIGINAL first incoming
    // word, before reloading it for FCHS. The second incoming word stays intact.
    asm volatile(
        "flds %[zero]\n\tflds %[denominator]\n\tfucompp\n\tflds %[one]\n\t"
        "fnstsw %%ax\n\ttestb $0x44, %%ah\n\tjnp 1f\n\tfdivs %[denominator]\n1:\t"
        "flds %[x]\n\tfadds %[shiftX]\n\tfstps %[x]\n\tflds %[y]\n\tfadds %[shiftY]\n\tfstps %[y]\n\t"
        "flds %[one]\n\tfdiv %%st(1), %%st\n\tfmuls %[half]\n\tfsubrs %[half]\n\t"
        "fstps %[bound]\n\tfstp %%st\n\tflds %[bound]\n\tfchs\n\tfld %%st\n\t"
        "flds %[x]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tjne 2f\n\t"
        "fstp %%st\n\tflds %[x]\n2:\tflds %[bound]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $5, %%ah\n\tjp 3f\n\tfstp %%st\n\tflds %[bound]\n3:\tfstps %[x]\n\t"
        "flds %[y]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tjne 4f\n\t"
        "fstp %%st\n\tflds %[y]\n4:\tflds %[bound]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $5, %%ah\n\tjp 5f\n\tfstp %%st\n\tflds %[bound]\n5:\t"
        "movl %[streamerCell], %[streamer]\n\tfstps %[y]"
        : [x] "+m"(frame.point.value[0]), [y] "+m"(frame.point.value[1]),
          [bound] "=m"(originalAcross), [streamer] "=&r"(streamer)
        : [denominator] "m"(frame.denominator.value[0]),
          [shiftX] "m"(frame.shift.value[0]), [shiftY] "m"(frame.shift.value[1]),
          [streamerCell] "m"(View(self)->streamer), [zero] "m"(Zero()),
          [one] "m"(One()), [half] "m"(Half())
        : "eax", "cc", "st", "st(1)", "st(2)", "memory");
    return streamer;
}
unsigned char* MixDragTarget(WorldMapScreen* self, DragFrame& frame) {
    unsigned char* streamer;
    asm volatile("flds %[oldX]\n\tfsubs %[half]\n\tmovl %[cell], %[streamer]\n\tfstps %[oldX]\n\t"
                 "flds %[oldY]\n\tfsubs %[half]\n\tfstps %[oldY]\n\t"
                 "flds %[oldX]\n\tfadds %[x]\n\tflds %[oldY]\n\tfadds %[y]\n\tfxch %%st(1)\n\t"
                 "fmuls %[half]\n\tfstps %[x]\n\tfmuls %[half]\n\tflds %[x]\n\tfadds %[half]\n\t"
                 "fstps %[x]\n\tfadds %[half]\n\tfstps %[y]"
        : [x] "+m"(frame.point.value[0]), [y] "+m"(frame.point.value[1]),
          [oldX] "+m"(frame.standing.value[0]), [oldY] "+m"(frame.standing.value[1]),
          [streamer] "=&r"(streamer)
        : [cell] "m"(View(self)->streamer), [half] "m"(Half())
        : "st", "st(1)", "memory");
    return streamer;
}
void ClampMarkerAxis(const float& placed, const float& far,
                     const volatile float& origin, const float& nearMargin,
                     const float& farMargin, volatile float& scratch, volatile float& output) {
    // Native tail writes high-X to S4, rested-X to S8, high-Y then rested-Y
    // to S4. The two output operands may therefore designate the same word.
    asm volatile("flds %[far]\n\tfsubs %[farMargin]\n\tfstps %[scratch]\n\t"
                 "flds %[origin]\n\tfadds %[nearMargin]\n\tflds %[placed]\n\tfcomp %%st(1)\n\t"
                 "fnstsw %%ax\n\ttestb $0x41, %%ah\n\tjne 1f\n\tfstp %%st\n\tflds %[placed]\n1:\t"
                 "flds %[scratch]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 2f\n\t"
                 "movl %[scratch], %%eax\n\tfstp %%st\n\tmovl %%eax, %[output]\n\tjmp 3f\n"
                 "2:\tfstps %[output]\n3:"
        : [scratch] "=m"(scratch), [output] "=m"(output)
        : [placed] "m"(placed), [far] "m"(far), [origin] "m"(origin),
          [nearMargin] "m"(nearMargin), [farMargin] "m"(farMargin)
        : "eax", "cc", "st", "st(1)", "memory");
}
void NormalizeCursorPoint(Pair& point) {
    // Subtract and add are not cancelled at x87 precision.
    asm volatile("flds %0\n\tfsubs %2\n\tflds %1\n\tfsubs %2\n\tfxch %%st(1)\n\t"
                 "fadds %2\n\tfstps %0\n\tfadds %2\n\tfstps %1"
        : "+m"(point.value[0]), "+m"(point.value[1]) : "m"(Half())
        : "st", "st(1)", "memory");
}
void ProjectCursor(WorldMapScreen* self, CursorFrame& frame, volatile float& zoom) {
    // 530CC0..530DC9: X quotient and placed X narrow, Y remains wide until
    // its native stores. The late zoom input becomes the original lower bound.
    asm volatile(
        "flds %[centreX]\n\tfsubs %[measureX]\n\tflds %[centreY]\n\tfsubs %[measureY]\n\t"
        "fxch %%st(1)\n\tfdivs %[width]\n\tfstps %[measureX]\n\tfdivs %[height]\n\t"
        "flds %[one]\n\tfdivs %[scale]\n\tflds %[measureX]\n\tfmul %%st(1), %%st\n\t"
        "fstps %[measureX]\n\tmovl %[measureX], %%eax\n\tmovl %%eax, %[centreX]\n\t"
        "fmul %%st(1), %%st\n\tfstps %[measureY]\n\tmovl %[measureY], %%eax\n\t"
        "movl %%eax, %[centreY]\n\tfstp %%st\n\t"
        "flds %[centreX]\n\tfadds %[pointX]\n\tfstps %[x]\n\tflds %[centreY]\n\tfadds %[pointY]\n\t"
        "flds %[x]\n\tfmuls %[width]\n\tfadds %[originX]\n\tfstps %[cursorX]\n\t"
        "fld %%st\n\tfmuls %[height]\n\tfadds %[originY]\n\tfstps %[cursorY]\n\t"
        "flds %[one]\n\tfdivs %[zoom]\n\tfmuls %[half]\n\tfstps %[zoom]\n\t"
        "flds %[one]\n\tfsubs %[zoom]\n\tfsts %[scale]\n\tflds %[x]\n\tfcomps %[zoom]\n\t"
        "fnstsw %%ax\n\ttestb $0x41, %%ah\n\tjne 1f\n\tflds %[x]\n\tjmp 2f\n1:\tflds %[zoom]\n2:\t"
        "flds %[scale]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 3f\n\t"
        "fstp %%st\n\tflds %[scale]\n3:\tfstps %[x]\n\tfstps %[scale]\n\t"
        "fcoms %[zoom]\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tje 4f\n\tfstp %%st\n\tflds %[zoom]\n4:\t"
        "flds %[scale]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 5f\n\t"
        "fstp %%st\n\tflds %[scale]\n5:\tfstps %[y]"
        : [centreX] "+m"(frame.centre.value[0]), [centreY] "+m"(frame.centre.value[1]),
          [measureX] "+m"(frame.measure.value[0]), [measureY] "+m"(frame.measure.value[1]),
          [x] "=m"(frame.placed.value[0]), [y] "=m"(frame.placed.value[1]),
          [scale] "+m"(frame.scale), [zoom] "+m"(zoom),
          [cursorX] "=m"(View(self)->cursorX), [cursorY] "=m"(View(self)->cursorY)
        : [pointX] "m"(frame.point.value[0]), [pointY] "m"(frame.point.value[1]),
          [width] "m"(View(self)->width), [height] "m"(View(self)->height),
          [originX] "m"(View(self)->originX), [originY] "m"(View(self)->originY),
          [one] "m"(One()), [half] "m"(Half())
        : "eax", "cc", "st", "st(1)", "st(2)", "memory");
}
void ProjectMarker(WorldMapScreen* self, PlacementFrame& frame, const volatile float& scale) {
    // The centre callback's physical cells become dx/dy, then the two shifts.
    // Keep these writes; a callback may retain its original output pointer.
    asm volatile("movl %[cursorX], %%eax\n\tmovl %[cursorY], %%edx\n\t"
                 "movl %%eax, %[x]\n\tflds %[x]\n\tfsubs %[centreX]\n\tmovl %%edx, %[y]\n\t"
                 "flds %[y]\n\tfsubs %[centreY]\n\tfxch %%st(1)\n\tfmuls %[scale]\n\t"
                 "fstps %[measureX]\n\tfmuls %[scale]\n\tflds %[centreX]\n\t"
                 "movl %[pointX], %%eax\n\tmovl %%eax, %[centreX]\n\tfadds %[measureX]\n\tfstps %[baseX]\n\t"
                 "flds %[centreY]\n\tmovl %[pointY], %%eax\n\tmovl %%eax, %[centreY]\n\t"
                 "fadd %%st(1), %%st\n\tfstps %[baseY]\n\tfstp %%st\n\t"
                 "flds %[centreX]\n\tfmuls %[width]\n\tflds %[centreY]\n\tfmuls %[height]\n\t"
                 "fxch %%st(1)\n\tfmuls %[scale]\n\tfstps %[centreX]\n\t"
                 "movl %[centreX], %%eax\n\tmovl %%eax, %[measureX]\n\t"
                 "fmuls %[scale]\n\tfstps %[centreY]\n\tmovl %[centreY], %%eax\n\t"
                 "flds %[baseX]\n\tmovl %%eax, %[measureY]\n\tfsubs %[measureX]\n\t"
                 "flds %[baseY]\n\tfsubs %[measureY]\n\tfxch %%st(1)\n\tfstps %[x]\n\tfstps %[y]"
        : [x] "=m"(frame.output.value[0]), [y] "=m"(frame.output.value[1]),
          [baseX] "=m"(frame.target.value[0]), [baseY] "=m"(frame.target.value[1]),
          [measureX] "=m"(frame.measure.value[0]), [measureY] "=m"(frame.measure.value[1]),
          [centreX] "+m"(frame.centre.value[0]), [centreY] "+m"(frame.centre.value[1])
        : [cursorX] "m"(View(self)->cursorX), [cursorY] "m"(View(self)->cursorY),
          [pointX] "m"(frame.point.value[0]), [pointY] "m"(frame.point.value[1]),
          [width] "m"(View(self)->width), [height] "m"(View(self)->height), [scale] "m"(scale)
        : "eax", "edx", "st", "st(1)", "memory");
}
void DistanceF32(const Pair& first, const Pair& second, float& distance) {
    asm volatile("flds %[x1]\n\tfsubs %[x2]\n\tflds %[y1]\n\tfsubs %[y2]\n\t"
                 "fld %%st\n\tfmul %%st(1), %%st\n\tfld %%st(2)\n\tfmul %%st(3), %%st\n\t"
                 "faddp %%st, %%st(1)\n\tfsqrt\n\tfstp %%st(2)\n\tfstp %%st\n\tfstps %[distance]"
        : [distance] "=m"(distance)
        : [x1] "m"(first.value[0]), [y1] "m"(first.value[1]),
          [x2] "m"(second.value[0]), [y2] "m"(second.value[1])
        : "st", "st(1)", "st(2)", "st(3)", "memory");
}
bool StrictlyLess(const float& first, const volatile float& second) {
    unsigned char result;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tsetnp %0"
        : "=qm"(result) : "m"(first), "m"(second) : "eax", "cc", "st");
    return result != 0;
}
bool OutsideSelection(WorldMapScreen* self, const Pair& own, const Pair& selected) {
    unsigned char outside;
    asm volatile("flds %[x1]\n\tfsubs %[x2]\n\tflds %[y1]\n\tfsubs %[y2]\n\t"
                 "fld %%st\n\tfmul %%st(1), %%st\n\tfld %%st(2)\n\tfmul %%st(3), %%st\n\t"
                 "faddp %%st, %%st(1)\n\tfsqrt\n\tfstp %%st(2)\n\tfstp %%st\n\t"
                 "fcomps %[radius]\n\tfnstsw %%ax\n\ttestb $1, %%ah\n\tsetz %[outside]"
        : [outside] "=qm"(outside)
        : [x1] "m"(own.value[0]), [y1] "m"(own.value[1]),
          [x2] "m"(selected.value[0]), [y2] "m"(selected.value[1]),
          [radius] "m"(View(self)->selectionRadius)
        : "eax", "cc", "st", "st(1)", "st(2)", "st(3)", "memory");
    return outside != 0;
}
void ReadCursor(Pair& cursor) {
    const float halfWidth = widescreen::HudHalfWidth(); // Keep the existing port view.
    asm volatile("fildl %[x]\n\tfsubs %[halfWidth]\n\tfstps %[outX]\n\t"
                 "fildl %[y]\n\tfsubs %[halfHeight]\n\tfstps %[outY]"
        : [outX] "=m"(cursor.value[0]), [outY] "=m"(cursor.value[1])
        : [x] "m"(input::CursorState::Global().x),
          [y] "m"(input::CursorState::Global().y),
          [halfWidth] "m"(halfWidth), [halfHeight] "m"(::nfs::frontend::FrontendReferenceHalfHeight())
        : "st", "memory");
}
void SetDragging(WorldMapScreen* self, unsigned message, unsigned char dragging) {
    // Hold the package name and engine from this operation's original packet.
    const char* name = static_cast<const char*>(View(self)->menu.package);
    void* engine = At<void*>(reinterpret_cast<void*>(NFS_AT(publishedFrontendController)),0);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(engine), reinterpret_cast<void*>(message), name, -4,
        0xff);
    View(self)->dragging = dragging;
}
} // namespace

void WorldMapScreen::DragMarker(volatile float* steps) {
    DragFrame frame;
    Scratch(frame);
    // The second centre call reuses the first across-output as its down-output.
    ElementCentre_524ee0(View(this)->legendMenu,&frame.placed.value[1],&frame.placed.value[0]);
    AddStep(frame.placed.value[1],steps[0],frame.placed.value[0]);
    ElementCentre_524ee0(View(this)->legendMenu,&frame.point.value[0],&frame.placed.value[1]);
    AddStep(frame.placed.value[1],steps[1],frame.placed.value[1]);
    ZeroPair(frame.shift);
    ElementFarCorner_515140(View(this)->mapWidget,&frame.far.value[0],&frame.far.value[1]);
    bool needed=false;
    if (View(this)->zoomLevel!=0 && !(IsZero(steps[0]) && IsZero(steps[1]))) {
        if (EdgeDistance(frame.placed.value[0],View(this)->originX,HorizontalMargin(),false,frame.shift.value[0])) {
            needed=!IsZero(frame.shift.value[0]);
        } else if (EdgeDistance(frame.placed.value[0],frame.far.value[0],HorizontalMargin(),true,frame.shift.value[0])) {
            needed=!IsZero(frame.shift.value[0]);
        } else if (EdgeDistance(frame.placed.value[1],View(this)->originY,TopMargin(),false,frame.shift.value[1])) {
            needed=!IsZero(frame.shift.value[1]);
        } else if (EdgeDistance(frame.placed.value[1],frame.far.value[1],BottomMargin(),true,frame.shift.value[1])) {
            needed=!IsZero(frame.shift.value[1]);
        }
    }
    if (needed) {
        math::PairOut_6515d0(View(this)->streamer+0x74,frame.point.value);
        SubtractHalf(frame.point);
        if (!IsZero(frame.shift.value[0])) DivideStep(steps[0],View(this)->width,frame.shift.value[0]);
        if (!IsZero(frame.shift.value[1])) DivideStep(steps[1],View(this)->height,frame.shift.value[1]);
        math::PairOut_6515d0(View(this)->streamer+0x1c,frame.denominator.value);
        auto* const beforeGetter=ClampDragTarget(this,frame,steps[0]);
        math::PairOut_6515d0(beforeGetter+0x74,frame.standing.value);
        auto* const cubic=MixDragTarget(this,frame)+0x74;
        PublishAndSnapPan(cubic,frame.point.value);
    }
    ClampMarkerAxis(frame.placed.value[0],frame.far.value[0],View(this)->originX,
                    HorizontalMargin(),HorizontalMargin(),steps[0],steps[1]);
    ClampMarkerAxis(frame.placed.value[1],frame.far.value[1],View(this)->originY,
                    TopMargin(),BottomMargin(),steps[0],steps[0]);
    const unsigned down=At<Word>(steps,0);
    const unsigned across=At<Word>(steps,4);
    PlaceMarkerWords(View(this)->legendMenu,across,down);
}

void WorldMapScreen::PanToCursor(volatile float& zoom) {
    CursorFrame frame;
    Scratch(frame);
    ElementCentre_524ee0(View(this)->legendMenu,&frame.centre.value[0],&frame.centre.value[1]);
    math::PairOut_6515d0(View(this)->streamer+0x74,frame.point.value);
    NormalizeCursorPoint(frame.point);
    math::PairOut_6515d0(View(this)->streamer+0x1c,frame.measure.value);
    ReciprocalOrOne(frame.measure.value[0],frame.scale);
    // Same callback output cells as the preceding denominator read.
    ElementCentre_524ee0(View(this)->mapWidget,&frame.measure.value[0],&frame.measure.value[1]);
    ProjectCursor(this,frame,zoom);
    math::PublishPairFrom<8,0,52,44>(View(this)->streamer+0x74,frame.placed.value);
}

void WorldMapScreen::ChangeMarkerNote(void* owner, unsigned key) {
    if (owner==nullptr) return;
    auto* const element=static_cast<FEObject*>(owner);
    void* const note=element->FindScript(reinterpret_cast<const void*>(key));
    if (note!=nullptr) {
        element->MakeScriptCurrent(note,0);
        At<unsigned>(note,0x10)=0;
    }
}

unsigned char WorldMapScreen::FindNearestMarker() {
    Pair cursor;
    ReadCursor(cursor);
    float best;
    asm volatile("movl $0x4cbebc20, %0" : "=m"(best));
    Pair bestPoint;
    Scratch(bestPoint);
    void* chosen=nullptr;
    auto* const anchor=reinterpret_cast<unsigned char*>(this)+0x150;
    auto* link=View(this)->iconHead;
    auto* node=link!=nullptr ? link-4 : nullptr;
    while (node!=anchor) {
        Pair placed;
        Scratch(placed);
        ElementCentre_524ee0(At<void*>(node,0xc),&placed.value[0],&placed.value[1]);
        const unsigned char excluded=At<unsigned char>(node,0x34);
        float distance;
        DistanceF32(cursor,placed,distance);
        if (excluded==0 && StrictlyLess(distance,View(this)->selectionRadius) && StrictlyLess(distance,best)) {
            // Native copies the three physical words, without further FLD/FSTP.
            asm volatile("movl %3, %%eax\n\tmovl %%eax, %0\n\tmovl %4, %%eax\n\tmovl %%eax, %1\n\t"
                         "movl %5, %%eax\n\tmovl %%eax, %2"
                : "=m"(bestPoint.value[0]), "=m"(bestPoint.value[1]), "=m"(best)
                : "m"(placed.value[0]), "m"(placed.value[1]), "m"(distance) : "eax", "memory");
            chosen=node;
        }
        link=At<unsigned char*>(node,4);
        node=link!=nullptr ? link-4 : nullptr; // Keep native broken-ring behavior.
    }
    if (chosen!=nullptr) {
        PlaceMarkerWords(View(this)->legendMenu,At<Word>(&bestPoint,0),At<Word>(&bestPoint,4));
        if (chosen==View(this)->selectedIcon) return 0;
        // Native holds the note owner BEFORE publishing the selected node.
        void* const owner=View(this)->legendMenu;
        View(this)->selectedIcon=chosen;
        ChangeMarkerNote(owner,0x001cbf71);
        return 1;
    }
    if (View(this)->selectedIcon==nullptr) return 0;
    ChangeMarkerNote(View(this)->legendMenu,0x7efe8ff4);
    View(this)->selectedIcon=nullptr;
    return 1; // AL contract; no interpretation is assigned to the upper bits.
}

void WorldMapScreen::PlaceMarkerFromMap(unsigned char* source, volatile unsigned& scaleCell) {
    PlacementFrame frame;
    Scratch(frame);
    math::PairOut_6515d0(source+0x1c,frame.measure.value);
    auto& scale=*reinterpret_cast<volatile FloatWord*>(&scaleCell);
    ReciprocalOrOne(frame.measure.value[0],scale);
    ZeroPair(frame.point);
    math::PairOut_6515d0(View(this)->streamer+0x74,frame.point.value);
    unsigned char* widget;
    asm volatile("flds %[x]\n\tfsubs %[half]\n\tmovl %[cell], %[widget]\n\tfstps %[x]\n\t"
                 "flds %[y]\n\tfsubs %[half]\n\tfstps %[y]"
        : [x] "+m"(frame.point.value[0]), [y] "+m"(frame.point.value[1]), [widget] "=&r"(widget)
        : [half] "m"(Half()), [cell] "m"(View(this)->mapWidget) : "st", "memory");
    ElementCentre_524ee0(widget,&frame.centre.value[0],&frame.centre.value[1]);
    ElementOrigin_514fd0(View(this)->mapWidget,&originX,&originY);
    ProjectMarker(this,frame,scale);
    ClampToBox_51fac0(this,&frame.output.value[0],&frame.output.value[1]);
    PlaceMarkerWords(View(this)->legendMenu,At<Word>(&frame.output,0),At<Word>(&frame.output,4));
}

void WorldMapScreen::UpdateHeldMarker() {
    if (IsZero(View(this)->panInputX) && IsZero(View(this)->panInputY)) {
        if (View(this)->dragging!=0) SetDragging(this,0x7e6687da,0);
        if (FindNearestMarker()!=0) PublishPrompts();
        return;
    }
    if (View(this)->dragging==0) SetDragging(this,0x9f710838,1);
    // Native loads Y then X after the emit callback, into a new two-word packet.
    volatile float steps[2];
    const unsigned down=At<Word>(this,0x12c);
    const unsigned across=At<Word>(this,0x128);
    asm volatile("movl %2, %0\n\tmovl %3, %1"
        : "=m"(steps[0]), "=m"(steps[1]) : "r"(across), "r"(down) : "memory");
    DragMarker(steps);
    if (View(this)->selectedIcon==nullptr) return;
    PlacementFrame frame;
    Scratch(frame);
    // Same measure cells used by the placing arm's denominator callback.
    ElementCentre_524ee0(View(this)->legendMenu,&frame.measure.value[0],&frame.measure.value[1]);
    void* const selected=View(this)->selectedIcon;
    ElementCentre_524ee0(At<void*>(selected,0xc),&frame.target.value[0],&frame.target.value[1]);
    if (!OutsideSelection(this,frame.measure,frame.target)) return;
    ChangeMarkerNote(View(this)->legendMenu,0x7efe8ff4);
    View(this)->selectedIcon=nullptr;
    PublishPrompts();
}

void WorldMapScreen::UpdateMarkerPlacement(volatile unsigned& quietOrScale) {
    auto* const source=View(this)->streamer;
    if (At<unsigned short>(source,0x44)!=0 || At<unsigned short>(source,0x70)!=0) {
        PlaceMarkerFromMap(source,quietOrScale);
        return;
    }
    if (At<unsigned char>(&quietOrScale,0)!=0) return;
    UpdateHeldMarker();
}
} // namespace nfs::frontend
