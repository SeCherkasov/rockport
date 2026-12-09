#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/frontend/resources/hud_drag_line_position.h"
#include "game/frontend/resources/hud_customization_index.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/string/formatting/formatter.h"
#include "game/frontend/resources/hud_layout_resources.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::math { float StepOfRevs(float); }
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
struct CarRecord {
    volatile unsigned identifier;
    unsigned unk_04;
    volatile unsigned linesCollection;
    unsigned char unk_0c[8];
};
static_assert(sizeof(CarRecord) == 0x14);
unsigned SelectLinesCollection() {
    if (At<unsigned>(NFS_AT(bss_00926064)) != 0u)
        return HashString(static_cast<volatile ::nfs::race::RuntimeLaunchOptions&>(::nfs::race::RuntimeLaunchOptions::Current()).playerCarName);
    const unsigned session = At<unsigned>(::nfs::race::PublishedRaceStatus::Address());
    const bool ownCar = session != 0u && At<int>(session + 0x1964) == 2;
    const unsigned state = At<unsigned>(NFS_AT(bss_0091CF90));
    unsigned wanted;
    if (ownCar) wanted = At<unsigned>(At<unsigned>(state + 0x10) + 0xa8);
    else {
        const unsigned player = At<unsigned>(state + 0x18);
        wanted = At<unsigned>(state + player * 0x18u + 0x2cu);
    }
    const unsigned table = At<unsigned>(state + 0x10) + 0x414u;
    for (unsigned i = 0; i < 0xc8u; ++i) {
        auto* const record = reinterpret_cast<CarRecord*>(table + i * sizeof(CarRecord));
        if (record->identifier == wanted) return record->linesCollection;
    }
    // Native 57C088/08A deliberately faults through the null record +8.
    return At<unsigned>(Opaque<unsigned>(0u) + 8u);
}
struct LinePair { unsigned split; unsigned normal; };
struct Rung { unsigned threshold; LinePair line; };
const Rung LowBand[] = {
    {NFS_AT(rdata_008A0E9C), {NFS_AT(rdata_008A0E98),NFS_AT(rdata_008A0E94)}},
    {NFS_AT(sharedFloat6000), {NFS_AT(rdata_008A0E90),NFS_AT(rdata_008A0E8C)}},
    {NFS_AT(rdata_008A0E88), {NFS_AT(rdata_008A0E84),NFS_AT(rdata_008A0E80)}}
};
const Rung MiddleBand[] = {
    {NFS_AT(rdata_008A0E74), {NFS_AT(rdata_00891184),NFS_AT(rdata_008A0E70)}},
    {NFS_AT(sharedNumeric7000), {NFS_AT(rdata_008A0E6C),NFS_AT(rdata_008A0E68)}},
    {NFS_AT(rdata_008A0E9C), {NFS_AT(rdata_008A0E64),NFS_AT(rdata_008A0E60)}},
    {NFS_AT(sharedFloat6000), {NFS_AT(rdata_008A0E5C),NFS_AT(rdata_008A0E58)}}
};
const Rung UpperBand[] = {
    {NFS_AT(rdata_008A0E4C), {NFS_AT(rdata_008A0E48),NFS_AT(rdata_008A0E44)}},
    {NFS_AT(sharedFloat8000), {NFS_AT(sharedFloat37),NFS_AT(rdata_008A0E40)}},
    {NFS_AT(rdata_008A0E74), {NFS_AT(rdata_008A0E90),NFS_AT(rdata_008A0E3C)}},
    {NFS_AT(sharedNumeric7000), {NFS_AT(rdata_008A0E38),NFS_AT(sharedSignedByteMaximum)}}
};
const Rung TopBand[] = {
    {NFS_AT(rdata_008A0E30), {NFS_AT(rdata_008A0E2C),NFS_AT(rdata_008A0E28)}},
    {NFS_AT(sharedFloat9000), {NFS_AT(sharedFloat37),NFS_AT(rdata_008A0E24)}},
    {NFS_AT(rdata_008A0E4C), {NFS_AT(rdata_008A0E20),NFS_AT(rdata_008A0E1C)}},
    {NFS_AT(sharedFloat8000), {NFS_AT(rdata_008A0E38),NFS_AT(rdata_008A0E18)}}
};
// FCOMP rather than FUCOM preserves the original unordered/exception behavior.
unsigned short Compare(unsigned bits, unsigned threshold) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "m"(bits), "m"(At<float>(threshold)) : "st", "memory");
    return status;
}
bool OrderedLess(unsigned short status) { return (status & 0x0500u) == 0x0100u; }
bool OrderedAtLeast(unsigned short status) { return (status & 0x0100u) == 0u; }
unsigned short CompareAndPublish(unsigned upper, unsigned hash, volatile unsigned* incoming) {
    unsigned short status;
    // Preserve 57C14D..160: first compare, late S8, hash store, then FNSTSW.
    asm volatile("flds %1\n\tfcomps %2\n\tmovl 4(%3), %%edx\n\tmovl %4, (%%edx)\n\tfnstsw %%ax"
        : "=a"(status) : "m"(upper), "m"(At<float>(NFS_AT(sharedNumeric7000))), "r"(incoming), "r"(hash)
        : "edx", "st", "memory");
    return status;
}
struct BandEntry { unsigned short band; unsigned short firstRung; };
BandEntry CompareUpperAndFirstRung(unsigned upper, unsigned lower) {
    unsigned short band, firstRung;
    // Keep the native extended lower on ST0 through the third-band branch.
    // A new FSTP32 here would add an underflow point for subnormal lower.
    asm volatile("flds %2\n\tfcomps %3\n\tflds %4\n\tfnstsw %%ax\n\t"
                 "movw %%ax, %%dx\n\ttestb $5, %%ah\n\tjp 1f\n\t"
                 "fcomps %5\n\tjmp 2f\n1:\n\tfcomps %6\n2:\n\tfnstsw %%ax"
        : "=&a"(firstRung), "=&d"(band)
        : "m"(upper), "m"(At<float>(NFS_AT(sharedFloat9000))), "m"(lower),
          "m"(At<float>(NFS_AT(rdata_008A0E4C))), "m"(At<float>(NFS_AT(rdata_008A0E30)))
        : "st", "cc", "memory");
    return {band, firstRung};
}
float LineValue(LinePair pair, bool split) { return At<float>(split ? pair.split : pair.normal); }
template<unsigned Count> float ChooseRung(const Rung (&rungs)[Count], LinePair fallback,
                                         unsigned lower, bool split, unsigned short firstStatus) {
    for (unsigned i = 0; i < Count; ++i) {
        const unsigned short status = i == 0 ? firstStatus : Compare(lower, rungs[i].threshold);
        if (OrderedAtLeast(status)) return LineValue(rungs[i].line, split);
    }
    return LineValue(fallback, split);
}
float SelectLinePosition(unsigned upper, unsigned lower, bool split, unsigned short firstBand) {
    if (OrderedLess(firstBand))
        return ChooseRung(LowBand, {NFS_AT(rdata_008A0E7C),NFS_AT(rdata_008A0E78)}, lower, split,
                          Compare(lower, LowBand[0].threshold));
    if (OrderedLess(Compare(upper, NFS_AT(sharedFloat8000))))
        return ChooseRung(MiddleBand, {NFS_AT(rdata_008A0E54),NFS_ADDR(HudDragMiddleBandNormalFallback())}, lower, split,
                          Compare(lower, MiddleBand[0].threshold));
    const BandEntry entry = CompareUpperAndFirstRung(upper, lower);
    if (OrderedLess(entry.band))
        return ChooseRung(UpperBand, {NFS_AT(rdata_0089D8D0),NFS_AT(rdata_008A0E34)}, lower, split, entry.firstRung);
    return ChooseRung(TopBand, {NFS_AT(rdata_008A0E14),NFS_AT(rdata_008A0E58)}, lower, split, entry.firstRung);
}
}
struct HudLayoutResources::DragLineResolution {
    volatile unsigned* incoming;
    attrib::CollectionHandle lines;
    attrib::CollectionHandle record;
    volatile int stage;
    unsigned reply;
};
void HudLayoutResources::ReleaseDragLineCredit(void* payload) {
    auto& work = *static_cast<DragLineResolution*>(payload);
    const int stage = work.stage;
    work.stage = stage - 1;
    // The original unwind entries are identical relays to HandleRelease.
    if (stage == 1) ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&work.record));
    else if (stage == 0) ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&work.lines));
}
void HudLayoutResources::UnwindDragLine(void* payload) {
    auto& work = *static_cast<DragLineResolution*>(payload);
    while (work.stage >= 0) platform::RunWithRuntimeCleanup(ReleaseDragLineCredit, UnwindDragLine, payload);
}
void HudLayoutResources::ResolveDragLineStages(void* payload) {
    auto& work = *static_cast<DragLineResolution*>(payload);
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(&work.lines, SelectLinesCollection());
    work.stage = 0;
    using Value = const unsigned* NFS_THISCALL(void*, unsigned, unsigned);
    const unsigned* value = CodeAt<Value>(0x00454810u)(&work.lines, 0xf1f5fbc7u, 0u);
    if (value == nullptr) value = CodeAt<const unsigned*(unsigned)>(0x006269b0u)(0xcu);
    using Bind = attrib::CollectionHandle* NFS_THISCALL(attrib::CollectionHandle*, void*, unsigned, void*);
    CodeAt<Bind>(0x004ab2c0u)(&work.record, const_cast<unsigned*>(value), 0u, nullptr);
    const unsigned base = work.record.base;
    const unsigned upper = At<unsigned>(base + 0x54);
    const unsigned lower = At<unsigned>(base + 0x58);
    const bool split = work.incoming[0] == 2u;
    // Native grants record credit after both fields and original S4 are read.
    work.stage = 1;
    char name[0x20];
    const float stepped = math::StepOfRevs(__builtin_bit_cast(float, upper));
    if (split) {
        const int rpm = math::IntegerConversion::ToInt32FromFloat(stepped);
        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0EB0)), rpm);
    } else {
        const int suffix = static_cast<int>(::nfs::frontend::HudCustomizationIndex());
        const int rpm = math::IntegerConversion::ToInt32FromFloat(stepped);
        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, reinterpret_cast<const char*>(NFS_AT(rdata_008A0E9C, 4)), rpm, suffix);
    }
    const unsigned hash = str::Hash(name);
    const unsigned short firstBand = CompareAndPublish(upper, hash, work.incoming);
    const float position = SelectLinePosition(upper, lower, split, firstBand);
    float* const output = reinterpret_cast<float*>(work.incoming[2]);
    *static_cast<volatile float*>(output) = position;
    work.stage = 0;
    ::nfs::attrib::HandleRelease(&work.record);
    work.stage = -1;
    // The 0x57C514 release leaves its full EAX live through the 0x57C529 return.
    work.reply = ::nfs::attrib::HandleReleaseWithReply(&work.lines);
}
unsigned __attribute__((noipa)) HudLayoutResources::DragLineArguments(volatile unsigned* incoming) {
    DragLineResolution work;
    work.incoming = incoming;
    work.stage = -1;
    platform::RunWithRuntimeCleanup(ResolveDragLineStages, UnwindDragLine, &work);
    return work.reply;
}
void HudLayoutResources::ResolveDragLine(unsigned layout, unsigned* texture, float* position) {
    volatile unsigned outgoing[3] = {layout, reinterpret_cast<unsigned>(texture), reinterpret_cast<unsigned>(position)};
    DragLineArguments(outgoing);
}
}

#include "game/frontend/resources/hud_rpm_numeric.h"
namespace nfs::frontend {
namespace {
struct LegacyRpmOwner final : HudRpmOwner {
    attrib::CollectionHandle lines;
    attrib::CollectionHandle record;
    unsigned CollectionKey() override { return SelectLinesCollection(); }
    void BindLines(unsigned key) override { attrib::CollectionHandle::BindPhysicsVehicle(&lines, key); }
    HudRpmRecord BindRecord() override {
        using Value = const unsigned* NFS_THISCALL(void*, unsigned, unsigned);
        const unsigned* value = CodeAt<Value>(0x00454810u)(&lines, 0xf1f5fbc7u, 0u);
        if (!value) value = CodeAt<const unsigned*(unsigned)>(0x006269b0u)(0xcu);
        using Bind = attrib::CollectionHandle* NFS_THISCALL(attrib::CollectionHandle*, void*, unsigned, void*);
        CodeAt<Bind>(0x004ab2c0u)(&record, const_cast<unsigned*>(value), 0u, nullptr);
        return {reinterpret_cast<const volatile float*>(record.base + 0x54),
                reinterpret_cast<const volatile float*>(record.base + 0x58)};
    }
    unsigned CustomizationIndex() override { return HudCustomizationIndex(); }
    void ReleaseRecord() override { attrib::HandleRelease(&record); }
    std::uintptr_t ReleaseLines() override { return attrib::HandleReleaseWithReply(&lines); }
};
HudRpmLinePair BorrowPair(LinePair pair) {
    return {reinterpret_cast<const volatile float*>(pair.split),
            reinterpret_cast<const volatile float*>(pair.normal)};
}
template<unsigned Count>
void BorrowRungs(HudRpmLineRung (&out)[Count], const Rung (&source)[Count]) {
    for (unsigned i = 0; i != Count; ++i)
        out[i] = {reinterpret_cast<const volatile float*>(source[i].threshold), BorrowPair(source[i].line)};
}
}
std::uintptr_t ResolveHudRpmLineLegacy(HudRpmArguments& incoming) {
    LegacyRpmOwner owner;
    HudRpmLineRung low[3], middle[4], upper[4], top[4];
    BorrowRungs(low, LowBand); BorrowRungs(middle, MiddleBand);
    BorrowRungs(upper, UpperBand); BorrowRungs(top, TopBand);
    const HudRpmLineData data{
        {reinterpret_cast<const volatile float*>(NFS_AT(sharedNumeric7000)),
         reinterpret_cast<const volatile float*>(NFS_AT(sharedFloat8000)),
         reinterpret_cast<const volatile float*>(NFS_AT(sharedFloat9000)),
         reinterpret_cast<const volatile float*>(NFS_AT(sharedFloat10000))},
        {{low, 3, BorrowPair({NFS_AT(rdata_008A0E7C), NFS_AT(rdata_008A0E78)})},
         {middle, 4, BorrowPair({NFS_AT(rdata_008A0E54), NFS_ADDR(HudDragMiddleBandNormalFallback())})},
         {upper, 4, BorrowPair({NFS_AT(rdata_0089D8D0), NFS_AT(rdata_008A0E34)})},
         {top, 4, BorrowPair({NFS_AT(rdata_008A0E14), NFS_AT(rdata_008A0E58)})}},
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0EB0)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0E9C, 4))};
    return ResolveHudRpmLine(owner, data, incoming);
}
} // namespace nfs::frontend
