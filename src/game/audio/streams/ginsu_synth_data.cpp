#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/streams/ginsu_synth_data.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void NFS_THISCALL ExpandPackedChain(void* self, int block); }

namespace nfs::audio {
namespace {
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
float Float(unsigned value) { return __builtin_bit_cast(float, value); }
int Add(int a, int b) { return Signed(Bits(a) + Bits(b)); }
int Sub(int a, int b) { return Signed(Bits(a) - Bits(b)); }
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
float Zero() { return NFS_OBJ(sharedFloatZero); }
float Half() { return NFS_OBJ(sharedGeneralHalf); }

struct RawRegisters { unsigned eax, ecx, edx; };
static_assert(sizeof(RawRegisters) == 12);

// FIST observes the current control word. FISUB/FISUBR uses the full signed
// integer before the remainder reaches its native single-precision cell.
struct RoundedCell { int nearest; int sign; };
RoundedCell RoundWithRemainder(float value, bool reverse) {
    int nearest;
    float remainder;
    if (reverse) {
        asm volatile("flds %2\n\tfistl %0\n\tfisubrl %0\n\tfstps %1"
            : "=m"(nearest), "=m"(remainder) : "m"(value) : "st");
    } else {
        asm volatile("flds %2\n\tfistl %0\n\tfisubl %0\n\tfstps %1"
            : "=m"(nearest), "=m"(remainder) : "m"(value) : "st");
    }
    return {nearest, Signed(__builtin_bit_cast(unsigned, remainder)) >> 31};
}

class SampleMap final {
public:
    explicit SampleMap(GinsuSynthData* data) : address_(reinterpret_cast<unsigned>(data)) {}
    int CycleCount() const { return Signed(Word(0x10)); }
    int SampleCount() const { return Signed(Word(0x14)); }
    unsigned Table() const { return Word(0x20); }
    float MinimumGap() const { return *reinterpret_cast<const volatile float*>(address_ + 0x28); }
    int ResidentBlock() const { return Signed(Word(0xac)); }
    float ResidentSample(unsigned slot) const {
        return *reinterpret_cast<const volatile float*>(address_ + 0x2c + slot * 4u);
    }
    int TableSample(unsigned table, int index) const {
        return *reinterpret_cast<const volatile int*>(table + Bits(index) * 4u);
    }
    void LoadBlock(int block) const {
        nfs::math::ExpandPackedChain(reinterpret_cast<void*>(address_), block);
    }
private:
    unsigned Word(unsigned offset) const {
        return *reinterpret_cast<const volatile unsigned*>(address_ + offset);
    }
    const unsigned address_;
};

struct PeriodPair { long double first, second; };
PeriodPair BottomPeriod(const SampleMap& map, RawRegisters& reply) {
    const unsigned table = map.Table();
    const int base = map.TableSample(table, 0);
    const int next = map.TableSample(table, 1);
    const int after = map.TableSample(table, 2);
    const int first = Sub(next, base);
    const int second = Sub(after, base);
    reply.eax = Bits(base); reply.ecx = Bits(second); reply.edx = Bits(first);
    return {static_cast<long double>(first), static_cast<long double>(second) * Half()};
}
PeriodPair LastPeriod(const SampleMap& map, RawRegisters& reply) {
    const int end = map.CycleCount();
    const unsigned table = map.Table();
    const int last = map.TableSample(table, end);
    const int beforeTwo = map.TableSample(table, Sub(end, 2));
    const int first = Sub(last, beforeTwo);
    const int second = Sub(last, map.TableSample(table, Sub(end, 1)));
    reply.eax = Bits(second); reply.ecx = table; reply.edx = Bits(end);
    return {static_cast<long double>(first) * Half(), static_cast<long double>(second)};
}
PeriodPair MiddlePeriod(const SampleMap& map, int index, RawRegisters& reply) {
    const unsigned table = map.Table();
    const int next = map.TableSample(table, Add(index, 1));
    const int before = map.TableSample(table, Sub(index, 1));
    const int here = map.TableSample(table, index);
    const int first = Sub(next, before);
    const int after = map.TableSample(table, Add(index, 2));
    const int second = Sub(after, here);
    reply.eax = Bits(index); reply.ecx = table; reply.edx = Bits(second);
    return {static_cast<long double>(first) * Half(), static_cast<long double>(second) * Half()};
}

__attribute__((noipa, force_align_arg_pointer))
long double NFS_THISCALL PeriodIncoming(
    GinsuSynthData* self, volatile unsigned* incoming, RawRegisters* reply) {
    SampleMap map(self);
    const int count = map.CycleCount();
    reply->eax = Bits(count);
    if (count < 1) return Zero();
    const RoundedCell rounded = RoundWithRemainder(Float(incoming[0]), false);
    int index = Add(rounded.nearest, rounded.sign);
    PeriodPair period;
    if (index < 1) {
        if (index < 0) { incoming[0] = 0; index = 0; }
        period = BottomPeriod(map, *reply);
    } else {
        const int upper = map.CycleCount();
        if (index >= Sub(upper, 1)) {
            if (index >= upper) {
                volatile float clamped = static_cast<float>(static_cast<long double>(upper));
                incoming[0] = __builtin_bit_cast(unsigned, static_cast<float>(clamped));
                index = Sub(upper, 1);
            }
            period = LastPeriod(map, *reply);
        } else {
            period = MiddlePeriod(map, index, *reply);
        }
    }
    const long double fraction = static_cast<long double>(Float(incoming[0])) - index;
    return period.first + fraction * (period.second - period.first);
}

struct LocatedCycle { int index, heldSample; };
class CycleBracket final {
public:
    CycleBracket(const SampleMap& map, int high, int sample)
        : map_(map), high_(high), sample_(sample) {}
    LocatedCycle Locate() {
        for (;;) {
            const unsigned table = map_.Table();
            const int bottom = map_.TableSample(table, low_);
            const int top = map_.TableSample(table, high_);
            const long double ratio = static_cast<long double>(Sub(sample_, bottom)) / Sub(top, bottom);
            volatile float span = static_cast<float>(ratio * Sub(high_, low_));
            const RoundedCell guessed = RoundWithRemainder(span, false);
            const int guess = Add(low_, Add(guessed.nearest, guessed.sign));
            const unsigned freshTable = map_.Table();
            const int here = map_.TableSample(freshTable, guess);
            if (sample_ < here) { PullLower(guess, here); continue; }
            if (sample_ >= map_.TableSample(freshTable, Add(guess, 1))) {
                PullUpper(guess, here); continue;
            }
            return {guess, here};
        }
    }
private:
    RoundedCell GapSteps(int distance) const {
        volatile float steps = static_cast<float>(static_cast<long double>(distance) / map_.MinimumGap());
        return RoundWithRemainder(steps, true);
    }
    void PullLower(int guess, int here) {
        const RoundedCell steps = GapSteps(Sub(here, sample_));
        const int limit = Add(Sub(guess, steps.nearest), steps.sign);
        if (limit > low_) low_ = limit;
        high_ = guess;
    }
    void PullUpper(int guess, int here) {
        const RoundedCell steps = GapSteps(Sub(sample_, here));
        low_ = Add(guess, 1);
        const int limit = Add(Add(guess, Sub(steps.nearest, steps.sign)), 1);
        if (limit < high_) high_ = limit;
    }
    const SampleMap& map_;
    int low_ = 0;
    int high_;
    const int sample_;
};

__attribute__((noipa, force_align_arg_pointer))
long double NFS_THISCALL PositionIncoming(
    GinsuSynthData* self, const volatile unsigned* incoming, RawRegisters* reply) {
    SampleMap map(self);
    const int high = map.CycleCount();
    if (high < 1) return Zero();
    const unsigned table = map.Table();
    const int first = map.TableSample(table, 0);
    const int sample = Signed(incoming[0]);
    reply->eax = table; reply->edx = Bits(first);
    if (sample <= first) return Zero();
    if (sample >= map.TableSample(table, high)) return static_cast<long double>(high);
    const LocatedCycle located = CycleBracket(map, high, sample).Locate();
    const int guess = located.index;
    const unsigned finalTable = map.Table();
    const int base = map.TableSample(finalTable, guess);
    const int finalSample = Signed(incoming[0]);
    const int next = map.TableSample(finalTable, Add(guess, 1));
    reply->eax = finalTable + Bits(guess) * 4u;
    reply->ecx = finalTable; reply->edx = Bits(located.heldSample);
    const long double origin = static_cast<long double>(base);
    return (static_cast<long double>(finalSample) - origin) /
        (static_cast<long double>(next) - origin) + guess;
}

short QuantizeSample(float value) {
    short result;
    asm volatile("fistps %0" : "=m"(result) : "t"(value) : "st");
    if (__builtin_bit_cast(unsigned short, result) == 0x8000u) {
        return __builtin_bit_cast(short, static_cast<unsigned short>(
            0x7fffu + (__builtin_bit_cast(unsigned, value) >> 31)));
    }
    return result;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL SamplesIncoming(
    GinsuSynthData* self, const volatile unsigned* incoming, unsigned incomingEax) {
    SampleMap map(self);
    const int start = Signed(incoming[0]);
    if (start < 0) return incomingEax & 0xffffff00u;
    const int count = Signed(incoming[1]);
    const int last = Sub(Add(start, count), 1);
    if (last >= map.SampleCount()) return Bits(last) & 0xffffff00u;
    const int block = start >> 5;
    if (block != map.ResidentBlock()) map.LoadBlock(block);
    unsigned slot = Bits(start) & 0x1fu;
    if (count <= 0) return 1;
    // The original output word is read only after the initial page-in callback.
    const unsigned output = incoming[2];
    int written = 0;
    do {
        const float value = map.ResidentSample(slot);
        const short word = QuantizeSample(value);
        ++slot;
        *reinterpret_cast<volatile short*>(output + Bits(written) * 2u) = word;
        if (slot == 0x20u) {
            map.LoadBlock(Add(map.ResidentBlock(), 1));
            slot = 0;
        }
        written = Add(written, 1);
    } while (written < count);
    return 1;
}
}  // namespace

long double NFS_THISCALL GinsuSynthData::CyclePeriod(GinsuSynthData* self, float position) {
    volatile unsigned incoming = __builtin_bit_cast(unsigned, position);
    RawRegisters reply = {0, reinterpret_cast<unsigned>(self), 0};
    return PeriodIncoming(self, &incoming, &reply);
}
long double NFS_THISCALL GinsuSynthData::FindCyclePosition(GinsuSynthData* self, int sample) {
    const volatile unsigned incoming = Bits(sample);
    RawRegisters reply = {0, reinterpret_cast<unsigned>(self), 0};
    return PositionIncoming(self, &incoming, &reply);
}
char NFS_THISCALL GinsuSynthData::ReadPcmSamples(
    GinsuSynthData* self, int start, int count, short* output) {
    const volatile unsigned incoming[3] = {Bits(start), Bits(count), reinterpret_cast<unsigned>(output)};
    return static_cast<char>(SamplesIncoming(self, incoming, 0) & 0xffu);
}

// Raw period/position entries keep the native output registers beside the wide
// ST0 result. Original S4 stays caller-owned, including period clamp writes.
#define GINSU_WIDE_ENTRY(name, helper) \
__attribute__((naked)) long double NFS_THISCALL name(GinsuSynthData*, unsigned) { \
    asm volatile("sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t" \
        "mov %%eax,0(%%esp)\n\tmov %%ecx,4(%%esp)\n\tmov %%edx,8(%%esp)\n\t" \
        "lea 16(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "lea 4(%%esp),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t.cfi_adjust_cfa_offset -8\n\t" \
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\t" \
        "mov 0(%%esp),%%eax\n\tmov 4(%%esp),%%ecx\n\tmov 8(%%esp),%%edx\n\t" \
        "lea 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $4" :: "i"(&helper)); \
    __builtin_unreachable(); \
}
GINSU_WIDE_ENTRY(CyclePeriodEntry, PeriodIncoming)
GINSU_WIDE_ENTRY(CyclePositionEntry, PositionIncoming)
#undef GINSU_WIDE_ENTRY

__attribute__((naked)) char NFS_THISCALL PcmSamplesEntry(GinsuSynthData*, int, int, short*) {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\tpush 0(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        ".cfi_adjust_cfa_offset -8\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret $12" :: "i"(&SamplesIncoming));
    __builtin_unreachable();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e14c0, nfs::audio::CyclePeriodEntry);
NFS_DIAGNOSTIC_CODE(0x004e14c0, nfs::audio::CyclePeriodEntry);
NFS_BIND_CODE(0x004e15e0, nfs::audio::CyclePositionEntry);
NFS_DIAGNOSTIC_CODE(0x004e15e0, nfs::audio::CyclePositionEntry);
NFS_BIND_CODE(0x004e1740, nfs::audio::PcmSamplesEntry);
NFS_DIAGNOSTIC_CODE(0x004e1740, nfs::audio::PcmSamplesEntry);
