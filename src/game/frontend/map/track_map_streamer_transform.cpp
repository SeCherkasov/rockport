#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* NFS_THISCALL PairOut_6515d0(void*, void*);
template<unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPairFrom(void*, const float*);
}
namespace nfs::shape11 {
template<unsigned Target, unsigned Second>
void InitTwoParts(unsigned char*, void*);
}
namespace nfs::race {
void NFS_THISCALL GRaceParameters_GetBoundingBox(void*, float*, float*);
}

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short HalfWord __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));

template<class T>
volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(object) + offset);
}
unsigned char* Part(UITrackMapStreamer* self, unsigned offset) {
    return reinterpret_cast<unsigned char*>(self) + offset;
}
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The existing pair publisher is thiscall with one stack word. Its raw EAX
// is forwarded without assigning a result meaning to its void C++ API.
__attribute__((naked, noipa)) unsigned NFS_THISCALL PublishPairReply(
    void*, const float*) {
    asm volatile("jmp %P0" : : "i"(
        &math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>) : "memory");
}

// Native FCOMP, rather than an unordered comparison: ties and unordered
// comparisons select the second half; the original exception behavior stays.
bool FirstHalfIsLarger(const float& first, const float& second) {
    unsigned short status;
    asm volatile("flds %1; fcomps %2; fnstsw %%ax"
                 : "=a"(status) : "m"(first), "m"(second) : "st");
    return (status & 0x4100u) == 0;
}
}

void UITrackMapStreamer::CalculateSquare(const float* size, const float* place,
                                         float* corners) {
    const float half = Constant(NFS_AT(sharedGeneralHalf));
    const long double halfSizeX = static_cast<long double>(size[0]) * half;
    volatile float backX = static_cast<float>(place[0] - halfSizeX);
    const long double halfSizeY = static_cast<long double>(size[1]) * half;
    volatile float backY = static_cast<float>(place[1] - halfSizeY);
    volatile float frontX = static_cast<float>(halfSizeX + place[0]);
    const long double frontY = halfSizeY + place[1];
    float halfX = static_cast<float>((static_cast<long double>(frontX) - backX) * half);
    float halfY = static_cast<float>((frontY - backY) * half);
    const long double reach = FirstHalfIsLarger(halfX, halfY) ? halfX : halfY;
    const long double middleX = static_cast<long double>(halfX) + backX;
    volatile float middleY = static_cast<float>(static_cast<long double>(halfY) + backY);
    corners[0] = static_cast<float>(middleX - reach);
    corners[1] = static_cast<float>(static_cast<long double>(middleY) - reach);
    corners[2] = static_cast<float>(middleX + reach);
    corners[3] = static_cast<float>(static_cast<long double>(middleY) + reach);
}

unsigned UITrackMapStreamer::UpdateMapBody(UITrackMapStreamer* self) {
    if (Field<Pointer>(self, 0x10) == nullptr) return 0;
    float size[2];
    float place[2];
    math::PairOut_6515d0(Part(self, 0x1c), size);
    math::PairOut_6515d0(Part(self, 0x74), place);
    float corners[4];
    CalculateSquare(size, place, corners);
    auto* target = static_cast<FEObject*>(Field<Pointer>(self, 0x10));
    target->WriteVector2(5, corners, 0);
    Field<Word>(target, 0x1c) |= 0x400000u;
    target = static_cast<FEObject*>(Field<Pointer>(self, 0x10));
    void* const reply = target->WriteVector2(6, corners + 2, 0);
    Field<Word>(target, 0x1c) |= 0x400000u;
    return reinterpret_cast<unsigned>(reply);
}

unsigned UITrackMapStreamer::CalculateBoundsFromCells(
    UITrackMapStreamer* self, volatile unsigned* incoming, unsigned reply) {
    void* const record = Field<Pointer>(self, 0xc);
    if (record == nullptr) return reply;
    float first[2];
    float second[2];
    race::GRaceParameters_GetBoundingBox(record, first, second);
    const long double lowX = static_cast<long double>(first[0]) -
        *reinterpret_cast<volatile const float*>(NFS_AT(rdata_00899E64));
    // Native reads low after the callback, then high after both low stores.
    auto* const low = reinterpret_cast<volatile float*>(incoming[0]);
    low[0] = static_cast<float>(lowX);
    low[1] = static_cast<float>(static_cast<long double>(first[1]) +
        *reinterpret_cast<volatile const float*>(NFS_AT(rdata_00899E64)));
    const unsigned highWord = incoming[1];
    auto* const high = reinterpret_cast<volatile float*>(highWord);
    high[0] = static_cast<float>(static_cast<long double>(second[0]) +
        *reinterpret_cast<volatile const float*>(NFS_AT(rdata_00899E64)));
    high[1] = static_cast<float>(static_cast<long double>(second[1]) -
        *reinterpret_cast<volatile const float*>(NFS_AT(rdata_00899E64)));
    return highWord;
}

unsigned UITrackMapStreamer::InitializePartsBody(UITrackMapStreamer* self) {
    shape11::InitTwoParts<0x6519e0u, 0x2cu>(Part(self, 0x1c),
        *reinterpret_cast<void* volatile*>(NFS_AT(bss_009259BC)));
    shape11::InitTwoParts<0x6519e0u, 0x2cu>(Part(self, 0x74),
        *reinterpret_cast<void* volatile*>(NFS_AT(bss_009259BC)));
    return UpdateMap(self);
}

long double UITrackMapStreamer::ReciprocalScaleBody(UITrackMapStreamer* self) {
    float pair[2];
    math::PairOut_6515d0(Part(self, 0x1c), pair);
    const float one = Constant(NFS_AT(sharedUnitAndBaseInterface));
    if (pair[0] == Constant(NFS_AT(sharedFloatZero))) return one;
    return static_cast<long double>(one) / pair[0];
}

void* UITrackMapStreamer::ReadPanBody(UITrackMapStreamer* self, float* pair) {
    void* const reply = math::PairOut_6515d0(Part(self, 0x74), pair);
    auto* const output = static_cast<volatile float*>(pair);
    output[0] = static_cast<float>(static_cast<long double>(output[0]) -
        *reinterpret_cast<volatile const float*>(NFS_AT(sharedGeneralHalf)));
    output[1] = static_cast<float>(static_cast<long double>(output[1]) -
        *reinterpret_cast<volatile const float*>(NFS_AT(sharedGeneralHalf)));
    return reply;
}

unsigned UITrackMapStreamer::Reflow(UITrackMapStreamer* self, bool pan) {
    Field<unsigned char>(self, 0xcc) = 1;
    // Raw words keep initialization out of the FPU, matching native stores.
    float low[2];
    float high[2];
    Field<Word>(low, 0) = 0;
    Field<Word>(low, 4) = 0;
    Field<Word>(high, 0) = 0x3f800000u;
    Field<Word>(high, 4) = 0x3f800000u;
    CalculateBounds(self, low, high);
    float pair[2];
    if (pan) {
        const float half = Constant(NFS_AT(sharedGeneralHalf));
        pair[0] = static_cast<float>((static_cast<long double>(high[0]) + low[0]) * half);
        pair[1] = static_cast<float>((static_cast<long double>(high[1]) + low[1]) * half);
    } else {
        pair[0] = static_cast<float>(static_cast<long double>(high[0]) - low[0]);
        pair[1] = static_cast<float>(static_cast<long double>(low[1]) - high[1]);
    }
    return PublishPairReply(Part(self, pan ? 0x74 : 0x1c), pair);
}
unsigned UITrackMapStreamer::ZoomToTrackBody(UITrackMapStreamer* self) {
    return Reflow(self, false);
}
unsigned UITrackMapStreamer::PanToTrackBody(UITrackMapStreamer* self) {
    return Reflow(self, true);
}

unsigned UITrackMapStreamer::FreezePart(unsigned char* part, bool reset,
                                        bool keep) {
    const unsigned first = Field<Word>(part, 8);
    const unsigned second = Field<Word>(part, 0xc);
    if (reset) Field<HalfWord>(part, 0x28) = 0;
    Field<Word>(part, 0) = first;
    Field<Word>(part, 4) = second;
    if (!reset) Field<HalfWord>(part, 0x28) = 0;
    const unsigned third = Field<Word>(part, 0x34);
    const unsigned fourth = Field<Word>(part, 0x38);
    if (reset) Field<HalfWord>(part, 0x54) = 0;
    Field<Word>(part, 0x2c) = third;
    Field<Word>(part, 0x30) = fourth;
    if (!reset) Field<HalfWord>(part, 0x54) = 0;
    return reset ? (keep ? fourth : second) : 0;
}

unsigned UITrackMapStreamer::CommitScaleBody(UITrackMapStreamer* self,
                                             const float* pair) {
    auto* const part = Part(self, 0x1c);
    PublishPairReply(part, pair);
    return FreezePart(part, false, false);
}
unsigned UITrackMapStreamer::CommitPanBody(UITrackMapStreamer* self,
                                           const float* pair) {
    auto* const part = Part(self, 0x74);
    PublishPairReply(part, pair);
    return FreezePart(part, false, false);
}
unsigned UITrackMapStreamer::ResetPart(UITrackMapStreamer* self,
                                       unsigned char keep, bool pan) {
    Field<unsigned char>(self, 0xcc) = keep;
    auto* const part = Part(self, pan ? 0x74 : 0x1c);
    if (keep != 0) {
        if (pan) PanToTrack(self);
        else ZoomToTrack(self);
    } else {
        float pair[2];
        const unsigned word = pan ? 0x3f000000u : 0x3f800000u;
        Field<Word>(pair, 0) = word;
        Field<Word>(pair, 4) = word;
        PublishPairReply(part, pair);
    }
    return FreezePart(part, true, keep != 0);
}
unsigned UITrackMapStreamer::ResetScaleBody(UITrackMapStreamer* self,
                                            unsigned char keep) {
    return ResetPart(self, keep, false);
}
unsigned UITrackMapStreamer::ResetPanBody(UITrackMapStreamer* self,
                                          unsigned char keep) {
    return ResetPart(self, keep, true);
}

// Private aligned packets protect the original homes from compiler spills
// and tail-call argument normalization. Scalar bodies expose only native EAX.
#define MAP_FRONT0(Result, Name) \
__attribute__((naked)) Result NFS_THISCALL UITrackMapStreamer::Name(UITrackMapStreamer*) { \
    asm volatile("pushl %%ecx\n.cfi_adjust_cfa_offset 4\ncall %P0\n" \
                 "addl $4,%%esp\n.cfi_adjust_cfa_offset -4\nret" \
                 : : "i"(&UITrackMapStreamer::Name##Body) : "memory"); \
}
#define MAP_FRONT1(Result, Name, Type) \
__attribute__((naked)) Result NFS_THISCALL UITrackMapStreamer::Name(UITrackMapStreamer*, Type) { \
    asm volatile("pushl 4(%%esp)\n.cfi_adjust_cfa_offset 4\n" \
                 "pushl %%ecx\n.cfi_adjust_cfa_offset 4\ncall %P0\n" \
                 "addl $8,%%esp\n.cfi_adjust_cfa_offset -8\nret $4" \
                 : : "i"(&UITrackMapStreamer::Name##Body) : "memory"); \
}
#define MAP_FRONT_BYTE(Name) \
__attribute__((naked)) unsigned NFS_THISCALL UITrackMapStreamer::Name(UITrackMapStreamer*, unsigned char) { \
    asm volatile("movzbl 4(%%esp),%%eax\npushl %%eax\n.cfi_adjust_cfa_offset 4\n" \
                 "pushl %%ecx\n.cfi_adjust_cfa_offset 4\ncall %P0\n" \
                 "addl $8,%%esp\n.cfi_adjust_cfa_offset -8\nret $4" \
                 : : "i"(&UITrackMapStreamer::Name##Body) : "memory"); \
}
MAP_FRONT0(unsigned, UpdateMap)
MAP_FRONT0(unsigned, InitializeParts)
MAP_FRONT0(long double, ReciprocalScale)
MAP_FRONT0(unsigned, ZoomToTrack)
MAP_FRONT0(unsigned, PanToTrack)
MAP_FRONT1(void*, ReadPan, float*)
MAP_FRONT1(unsigned, CommitScale, const float*)
MAP_FRONT1(unsigned, CommitPan, const float*)
MAP_FRONT_BYTE(ResetScale)
MAP_FRONT_BYTE(ResetPan)
#undef MAP_FRONT0
#undef MAP_FRONT1
#undef MAP_FRONT_BYTE

__attribute__((naked)) void NFS_THISCALL UITrackMapStreamer::CalculateBounds(
    UITrackMapStreamer*, float*, float*) {
    asm volatile("pushl %%eax\n.cfi_adjust_cfa_offset 4\n"
                 "leal 8(%%esp),%%eax\npushl %%eax\n.cfi_adjust_cfa_offset 4\n"
                 "pushl %%ecx\n.cfi_adjust_cfa_offset 4\ncall %P0\n"
                 "addl $12,%%esp\n.cfi_adjust_cfa_offset -12\nret $8"
                 : : "i"(&UITrackMapStreamer::CalculateBoundsFromCells) : "memory");
}
}

NFS_BIND_CODE(0x00510b00, nfs::frontend::UITrackMapStreamer::UpdateMap);
NFS_DIAGNOSTIC_CODE(0x00510b00, nfs::frontend::UITrackMapStreamer::UpdateMap);
NFS_BIND_CODE(0x00510c10, nfs::frontend::UITrackMapStreamer::CalculateBounds);
NFS_DIAGNOSTIC_CODE(0x00510c10, nfs::frontend::UITrackMapStreamer::CalculateBounds);
NFS_BIND_CODE(0x00510c70, nfs::frontend::UITrackMapStreamer::InitializeParts);
NFS_DIAGNOSTIC_CODE(0x00510c70, nfs::frontend::UITrackMapStreamer::InitializeParts);
NFS_BIND_CODE(0x00510ca0, nfs::frontend::UITrackMapStreamer::ReciprocalScale);
NFS_DIAGNOSTIC_CODE(0x00510ca0, nfs::frontend::UITrackMapStreamer::ReciprocalScale);
NFS_BIND_CODE(0x00510ce0, nfs::frontend::UITrackMapStreamer::ReadPan);
NFS_DIAGNOSTIC_CODE(0x00510ce0, nfs::frontend::UITrackMapStreamer::ReadPan);
NFS_BIND_CODE(0x00510d30, nfs::frontend::UITrackMapStreamer::ZoomToTrack);
NFS_DIAGNOSTIC_CODE(0x00510d30, nfs::frontend::UITrackMapStreamer::ZoomToTrack);
NFS_BIND_CODE(0x00510da0, nfs::frontend::UITrackMapStreamer::PanToTrack);
NFS_DIAGNOSTIC_CODE(0x00510da0, nfs::frontend::UITrackMapStreamer::PanToTrack);
NFS_BIND_CODE(0x00510e20, nfs::frontend::UITrackMapStreamer::CommitScale);
NFS_DIAGNOSTIC_CODE(0x00510e20, nfs::frontend::UITrackMapStreamer::CommitScale);
NFS_BIND_CODE(0x00510e60, nfs::frontend::UITrackMapStreamer::CommitPan);
NFS_DIAGNOSTIC_CODE(0x00510e60, nfs::frontend::UITrackMapStreamer::CommitPan);
NFS_BIND_CODE(0x00510ed0, nfs::frontend::UITrackMapStreamer::ResetScale);
NFS_DIAGNOSTIC_CODE(0x00510ed0, nfs::frontend::UITrackMapStreamer::ResetScale);
NFS_BIND_CODE(0x00510f60, nfs::frontend::UITrackMapStreamer::ResetPan);
NFS_DIAGNOSTIC_CODE(0x00510f60, nfs::frontend::UITrackMapStreamer::ResetPan);
#else
#include "game/frontend/map/map_numeric.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::math { void Advance_6519e0(void*, float, float, float); }
#include <bit>
#include <cstring>
namespace nfs::frontend {
void MapArt::Vector(unsigned kind, const float* pair) {
    float* output = kind == 5 ? lower : upper;
    unsigned held[2]; std::memcpy(held, pair, 8);
    std::memcpy(output, held, 8);
}
void MapTransformPart::Read(float* pair) const {
    const unsigned first = axis[0].currentValueWord;
    std::memcpy(pair, &first, 4);
    const unsigned second = axis[1].currentValueWord;
    std::memcpy(pair + 1, &second, 4);
}
void MapTransformPart::Publish(const float* pair) {
    unsigned held[2]; std::memcpy(held, pair, 8);
    axis[0].PublishTargetValue(held[0]); axis[1].PublishTargetValue(held[1]);
}
unsigned MapTransformPart::Freeze(bool reset, bool keep) {
    const unsigned first = axis[0].targetValueWord, second = axis[0].targetSlopeWord;
    if (reset) axis[0].phase = 0;
    axis[0].currentValueWord = first; axis[0].currentSlopeWord = second;
    if (!reset) axis[0].phase = 0;
    const unsigned third = axis[1].targetValueWord, fourth = axis[1].targetSlopeWord;
    if (reset) axis[1].phase = 0;
    axis[1].currentValueWord = third; axis[1].currentSlopeWord = fourth;
    if (!reset) axis[1].phase = 0;
    return reset ? (keep ? fourth : second) : 0;
}
void TrackMapTransform::CalculateSquare(const float* size, const float* place, float* corners) {
    math::WithPrecision([&]<class Real>() {
        const Real halfSizeX = Real(size[0]) * Real(0.5);
        const float backX = math::StoreCalculation32(Real(place[0]) - halfSizeX);
        const Real halfSizeY = Real(size[1]) * Real(0.5);
        const float backY = math::StoreCalculation32(Real(place[1]) - halfSizeY);
        const float frontX = math::StoreCalculation32(halfSizeX + place[0]);
        const Real frontY = halfSizeY + place[1];
        const float halfX = math::StoreCalculation32((Real(frontX) - backX) * Real(0.5));
        const float halfY = math::StoreCalculation32((frontY - backY) * Real(0.5));
        const Real reach = halfX > halfY ? halfX : halfY;
        const Real middleX = Real(halfX) + backX;
        const float middleY = math::StoreCalculation32(Real(halfY) + backY);
        corners[0] = math::StoreCalculation32(middleX - reach);
        corners[1] = math::StoreCalculation32(Real(middleY) - reach);
        corners[2] = math::StoreCalculation32(middleX + reach);
        corners[3] = math::StoreCalculation32(Real(middleY) + reach);
    });
}
void TrackMapTransform::UpdateMap() {
    if (target == nullptr) return;
    float size[2], place[2], corners[4]; scale.Read(size); pan.Read(place);
    CalculateSquare(size, place, corners);
    MapArt* output = target; output->Vector(5, corners); output->flags |= 0x400000u;
    output = target; output->Vector(6, corners + 2); output->flags |= 0x400000u;
}
void TrackMapTransform::CalculateBounds(float* const volatile& low, float* const volatile& high) {
    TrackMapBounds* const record = bounds;
    if (record == nullptr) return;
    float first[2], second[2]; record->Read(first, second);
    math::WithPrecision([&]<class Real>() {
        const Real lowX = Real(first[0]) - Real(0.125);
        float* const outputLow = low;
        outputLow[0] = math::StoreCalculation32(lowX);
        outputLow[1] = math::StoreCalculation32(Real(first[1]) + Real(0.125));
        float* const outputHigh = high;
        outputHigh[0] = math::StoreCalculation32(Real(second[0]) + Real(0.125));
        outputHigh[1] = math::StoreCalculation32(Real(second[1]) - Real(0.125));
    });
}
void TrackMapTransform::InitializeParts(unsigned stepWord) {
    for (auto& curve : scale.axis) math::Advance_6519e0(&curve, std::bit_cast<float>(stepWord), 0, 0);
    for (auto& curve : pan.axis) math::Advance_6519e0(&curve, std::bit_cast<float>(stepWord), 0, 0);
    UpdateMap();
}
math::Calculation TrackMapTransform::ReciprocalScale() {
    float pair[2]; scale.Read(pair);
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return pair[0] == 0 ? Real(1) : Real(1) / pair[0];
    });
}
void TrackMapTransform::ReadPan(float* pair) {
    pan.Read(pair);
    math::WithPrecision([&]<class Real>() {
        pair[0] = math::StoreCalculation32(Real(pair[0]) - Real(0.5));
        pair[1] = math::StoreCalculation32(Real(pair[1]) - Real(0.5));
    });
}
void TrackMapTransform::Reflow(bool panPart) {
    keep = 1;
    float low[2]{0, 0}, high[2]{1, 1}, pair[2];
    float* lowCell = low; float* highCell = high; CalculateBounds(lowCell, highCell);
    math::WithPrecision([&]<class Real>() {
        if (panPart) {
            pair[0] = math::StoreCalculation32((Real(high[0]) + low[0]) * Real(0.5));
            pair[1] = math::StoreCalculation32((Real(high[1]) + low[1]) * Real(0.5));
        } else {
            pair[0] = math::StoreCalculation32(Real(high[0]) - low[0]);
            pair[1] = math::StoreCalculation32(Real(low[1]) - high[1]);
        }
    });
    (panPart ? pan : scale).Publish(pair);
}
void TrackMapTransform::Commit(const float* pair, bool panPart) {
    auto& part = panPart ? pan : scale; part.Publish(pair); part.Freeze(false, false);
}
unsigned TrackMapTransform::Reset(unsigned char retain, bool panPart) {
    keep = retain;
    auto& part = panPart ? pan : scale;
    if (retain != 0) Reflow(panPart);
    else { const float value = panPart ? 0.5f : 1.f; float pair[2]{value, value}; part.Publish(pair); }
    return part.Freeze(true, retain != 0);
}
}
#endif
