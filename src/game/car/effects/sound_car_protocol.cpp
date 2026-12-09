#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/car/effects/soundcar.h"
#include "game/sim/registered_interface.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::car {
namespace {
struct __attribute__((may_alias)) BehaviorOwner {
    unsigned unk_00;
    void* volatile bindings;
};
static_assert(offsetof(BehaviorOwner, bindings) == 4);

struct __attribute__((may_alias)) RangeTable {
    unsigned unk_00;
    long double NFS_THISCALL (*ReadPosition)(void*);
    unsigned char unk_08[0x14];
    long double NFS_THISCALL (*ReadLevel)(void*);
    unsigned char NFS_THISCALL (*ReadFlag)(void*);
};
static_assert(offsetof(RangeTable, ReadLevel) == 0x1c);
static_assert(offsetof(RangeTable, ReadFlag) == 0x20);
struct __attribute__((may_alias)) RangeSource { const RangeTable* volatile table; };
struct __attribute__((may_alias)) ControlTable {
    unsigned unk_00[2];
    const void* NFS_THISCALL (*ReadBlock)(void*);
};
struct __attribute__((may_alias)) ControlSource { const ControlTable* volatile table; };
struct __attribute__((may_alias)) TransmissionTable {
    unsigned unk_00;
    unsigned NFS_THISCALL (*ReadState)(void*);
};
struct __attribute__((may_alias)) TransmissionSource {
    const TransmissionTable* volatile table;
};
struct __attribute__((may_alias)) StateTable {
    unsigned char unk_00[0x34];
    long double NFS_THISCALL (*ReadLevel)(void*);
};
struct __attribute__((may_alias)) StateSource { const StateTable* volatile table; };
struct __attribute__((may_alias)) GateTable {
    unsigned char unk_00[0xc];
    unsigned char NFS_THISCALL (*IsEnabled)(void*);
};
struct __attribute__((may_alias)) GateSource { const GateTable* volatile table; };
struct __attribute__((may_alias)) MeterTable {
    unsigned char unk_00[0x14];
    long double NFS_THISCALL (*ReadLevel)(void*);
    unsigned char NFS_THISCALL (*IsSuppressed)(void*);
};
struct __attribute__((may_alias)) MeterSource { const MeterTable* volatile table; };
struct __attribute__((may_alias)) OwnerTable {
    unsigned char unk_00[0x58];
    unsigned NFS_THISCALL (*ReadState)(void*);
    unsigned char unk_5c[0x54];
    long double NFS_THISCALL (*ReadLevel)(void*);
};
static_assert(offsetof(OwnerTable, ReadLevel) == 0xb0);
struct __attribute__((may_alias)) OwnerSource { const OwnerTable* volatile table; };

struct __attribute__((may_alias)) EntryTable {
    unsigned unk_00;
    long double NFS_THISCALL (*ReadLevel)(void*, unsigned);
    unsigned NFS_THISCALL (*Count)(void*);
    unsigned unk_0c;
    void NFS_THISCALL (*Touch)(void*, unsigned);
    unsigned unk_14;
    long double NFS_THISCALL (*ReadValue18)(void*, unsigned);
    unsigned char unk_1c[8];
    unsigned char NFS_THISCALL (*ReadFlag)(void*, unsigned);
    long double NFS_THISCALL (*ReadValue28)(void*, unsigned);
    unsigned unk_2c;
    long double NFS_THISCALL (*ReadOffset)(void*, unsigned);
    long double NFS_THISCALL (*ReadBand)(void*, unsigned);
    long double NFS_THISCALL (*ReadSpread)(void*, unsigned);
    unsigned char unk_3c[8];
    const void* NFS_THISCALL (*ReadRecord)(void*, unsigned);
    void NFS_THISCALL (*Prepare)(void*, unsigned);
    unsigned char unk_4c[0x10];
    long double NFS_THISCALL (*ReadValue5C)(void*);
    long double NFS_THISCALL (*ReadValue60)(void*);
};
static_assert(offsetof(EntryTable, ReadFlag) == 0x24);
static_assert(offsetof(EntryTable, ReadOffset) == 0x30);
static_assert(offsetof(EntryTable, ReadRecord) == 0x44);
static_assert(offsetof(EntryTable, Prepare) == 0x48);
static_assert(offsetof(EntryTable, ReadValue5C) == 0x5c);
static_assert(offsetof(EntryTable, ReadValue60) == 0x60);
struct __attribute__((may_alias)) EntrySource { const EntryTable* volatile table; };
struct __attribute__((may_alias)) SoundTable {
    unsigned char unk_00[0x2c];
    void NFS_THISCALL (*PublishEntry)(void*, void*, unsigned, unsigned);
};
static_assert(offsetof(SoundTable, PublishEntry) == 0x2c);
struct __attribute__((may_alias)) SoundObject { const SoundTable* volatile table; };
struct __attribute__((may_alias)) MappingProfile {
    unsigned char unk_00[0x58];
    volatile float high;
    volatile unsigned lowBits;
};
static_assert(offsetof(MappingProfile, lowBits) == 0x5c);
struct __attribute__((may_alias)) RawWord { volatile unsigned value; };
struct __attribute__((may_alias)) RawFloat { volatile float value; };
struct __attribute__((may_alias)) EntryPosition {
    volatile float offset;
    volatile float spread;
};
struct __attribute__((may_alias)) ServiceOutput {
    unsigned unk_00;
    volatile float normalizedPosition;
    volatile unsigned controls[3];
    volatile float flooredControl;
    volatile unsigned transmissionState;
    volatile float entryLevels[4];
    unsigned char unk_2c[8];
    volatile float entryValue60;
    volatile float entryValue5C;
    volatile float ownerLevel;
    volatile float meterLevel;
    attrib::CollectionHandle entryCollections[4];
    volatile float mappingInput;
    EntryPosition entryPositions[4];
    volatile float entryValues18[4];
    volatile float entryValues28[4];
    volatile unsigned char entryFlags[4];
    unsigned unk_dc;
    volatile unsigned char rangeFlag;
    unsigned char unk_e1[3];
    volatile float rangeLevel;
    unsigned char unk_e8[0xc];
    volatile float stateLevel;
    volatile unsigned state;
};
static_assert(offsetof(ServiceOutput, transmissionState) == 0x18);
static_assert(offsetof(ServiceOutput, entryLevels) == 0x1c);
static_assert(offsetof(ServiceOutput, entryValue60) == 0x34);
static_assert(offsetof(ServiceOutput, entryCollections) == 0x44);
static_assert(offsetof(ServiceOutput, mappingInput) == 0x94);
static_assert(offsetof(ServiceOutput, entryPositions) == 0x98);
static_assert(offsetof(ServiceOutput, entryValues18) == 0xb8);
static_assert(offsetof(ServiceOutput, entryValues28) == 0xc8);
static_assert(offsetof(ServiceOutput, entryFlags) == 0xd8);
static_assert(offsetof(ServiceOutput, rangeFlag) == 0xe0);
static_assert(offsetof(ServiceOutput, rangeLevel) == 0xe4);
static_assert(offsetof(ServiceOutput, stateLevel) == 0xf4);
static_assert(offsetof(ServiceOutput, state) == 0xf8);
static_assert(sizeof(ServiceOutput) == 0xfc);

float ReadZero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero, 0));
}
float ReadOne() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface, 0));
}
float ReadFloor() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedVehicleAndMathNegativeOne, 0));
}
float ReadBandScale() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloat0p2, 0));
}
float ReadOwnerScale() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFullTurnRadians, 0));
}
// These stores are the native x87 publication boundaries. Keep the return
// in physical ST0 until its specified destination, including FCHS results.
__attribute__((always_inline)) inline void PublishFloat(volatile float& to,
                                                       long double value) {
    asm volatile("fstps %0" : "=m"(to) : "t"(value) : "st", "memory");
}
__attribute__((always_inline)) inline long double PublishScratchWide(
    volatile float& to, long double value) {
    asm volatile("fsts %0" : "=m"(to), "+t"(value) :: "memory");
    return value;
}
void* FindBinding(void* owner, unsigned key) {
    return stl::SortedFindValue8(static_cast<BehaviorOwner*>(owner)->bindings, key);
}

struct SoundService {
    SoundCar* const car;
    volatile unsigned* const originalWord;
    ServiceOutput* const output;

    volatile float& ScratchFloat() const {
        return reinterpret_cast<volatile RawFloat*>(originalWord)->value;
    }
    void StoreScratch(unsigned bits) const {
        *originalWord = bits;
        asm volatile("" ::: "memory");
    }
    float SampleControl(void* source, unsigned offset, bool useFloor) const {
        const auto* const table = static_cast<ControlSource*>(source)->table;
        const void* const block = table->ReadBlock(source);
        const unsigned bits = reinterpret_cast<const RawWord*>(
            static_cast<const unsigned char*>(block) + offset)->value;
        StoreScratch(bits);
        const float first = ScratchFloat();
        if (!(first < ReadOne())) {
            return ReadOne();
        }
        const float second = ScratchFloat();
        const float floor = useFloor ? ReadFloor() : ReadZero();
        if (floor > second) {
            return useFloor ? floor : 0.0f;
        }
        return second;
    }
    void MapRange(void* initialSource) const {
        const auto* table = static_cast<RangeSource*>(initialSource)->table;
        PublishFloat(ScratchFloat(), table->ReadPosition(initialSource));
        const auto* const profile = static_cast<MappingProfile*>(car->mappingProfile);
        const unsigned lowBits = profile->lowBits;
        // Native6941A7 reads low before the FLD of high.
        asm volatile("" : : "r"(lowBits) : "memory");
        const float low = __builtin_bit_cast(float, lowBits);
        volatile float span;
        PublishFloat(span, static_cast<long double>(profile->high) - low);
        long double position = ReadZero();
        asm volatile("" : "+t"(position) :: "memory");
        if (span > ReadZero()) {
            const long double ratio = PublishScratchWide(
                ScratchFloat(), (static_cast<long double>(ScratchFloat()) - low) / span);
            if (!(ratio < ReadOne())) {
                position = ReadOne();
            } else {
                position = ScratchFloat();
                if (ReadZero() > ScratchFloat()) {
                    position = ReadZero();
                }
            }
        }
        PublishFloat(car->mappedRange,
                     static_cast<long double>(output->mappingInput) * span + low);
        PublishFloat(output->normalizedPosition, position);
        void* source = car->rangeSource;
        table = static_cast<RangeSource*>(source)->table;
        output->rangeFlag = table->ReadFlag(source);
        source = car->rangeSource;
        table = static_cast<RangeSource*>(source)->table;
        PublishFloat(output->rangeLevel, table->ReadLevel(source));
        source = car->transmissionSource;
        const auto* const transmission = static_cast<TransmissionSource*>(source)->table;
        output->transmissionState = transmission->ReadState(source);
    }
    void CopyControlsAndState(void* initialSource) const {
        // Native uses the held initial +64 for sample one, then reloads it.
        asm volatile("" : : "r"(initialSource) : "memory");
        volatile float first = SampleControl(initialSource, 0x14, false);
        volatile float second = SampleControl(car->controlSource, 0x18, false);
        volatile float third = SampleControl(car->controlSource, 0x1c, false);
        PublishFloat(output->flooredControl, SampleControl(car->controlSource, 4, true));
        output->controls[0] = __builtin_bit_cast(unsigned, static_cast<float>(first));
        output->controls[1] = __builtin_bit_cast(unsigned, static_cast<float>(second));
        output->controls[2] = __builtin_bit_cast(unsigned, static_cast<float>(third));
        if (car->stateOverride != 0) {
            output->state = 3;
            return;
        }
        void* const owner = car->sourceOwner;
        const auto* const ownerTable = static_cast<OwnerSource*>(owner)->table;
        if (ownerTable->ReadState(owner) == 6) {
            output->state = 4;
            return;
        }
        void* const gate = car->stateGate;
        if (gate != nullptr) {
            const auto* const gateTable = static_cast<GateSource*>(gate)->table;
            if (gateTable->IsEnabled(gate) == 0) {
                output->state = 1;
                return;
            }
        }
        if (car->stateSource != nullptr) {
            output->state = 2;
            void* const source = car->stateSource;
            const auto* const table = static_cast<StateSource*>(source)->table;
            PublishFloat(output->stateLevel, table->ReadLevel(source));
        }
    }
    void CopyMeter() const {
        void* const initial = car->meterSource;
        if (initial != nullptr) {
            const auto* const table = static_cast<MeterSource*>(initial)->table;
            if (table->IsSuppressed(initial) != 0) {
                reinterpret_cast<volatile RawWord*>(&output->meterLevel)->value = 0;
            } else {
                void* const fresh = car->meterSource;
                const auto* const freshTable = static_cast<MeterSource*>(fresh)->table;
                PublishFloat(output->meterLevel, freshTable->ReadLevel(fresh));
            }
        }
        void* const owner = car->sourceOwner;
        const auto* const table = static_cast<OwnerSource*>(owner)->table;
        long double ownerLevel = table->ReadLevel(owner);
        asm volatile("" : "+t"(ownerLevel) :: "memory");
        PublishFloat(output->ownerLevel,
                     ownerLevel * static_cast<long double>(ReadOwnerScale()));
    }
};

struct EntryService {
    const SoundService* const service;
    const unsigned index;
    const unsigned lane;
    volatile float level;
    volatile float offset;
    attrib::CollectionHandle outer;
    attrib::CollectionHandle inner;
    volatile unsigned credits = 0;

    void* Source() const { return service->car->entrySource; }
    static const EntryTable* Table(void* source) {
        return static_cast<EntrySource*>(source)->table;
    }
    static void ReleaseInner(void* payload) {
        auto& state = *static_cast<EntryService*>(payload);
        attrib::HandleRelease(&state.inner);
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<EntryService*>(payload);
        if (state.credits == 2) {
            state.credits = 1;
            platform::RunWithRuntimeCleanup(&ReleaseInner, &ReleaseRemaining, payload);
        } else if (state.credits == 1) {
            state.credits = 0;
            attrib::HandleRelease(&state.outer);
        }
    }
    static void Fill(void* payload) {
        auto& state = *static_cast<EntryService*>(payload);
        auto& service = *state.service;
        auto* const output = service.output;
        void* source = state.Source();
        Table(source)->Prepare(source, state.index);
        source = state.Source();
        Table(source)->Touch(source, state.index);
        source = state.Source();
        PublishFloat(state.level, Table(source)->ReadLevel(source, state.index));
        source = state.Source();
        PublishFloat(state.offset, Table(source)->ReadOffset(source, state.index));
        source = state.Source();
        long double bandReply = Table(source)->ReadBand(source, state.index);
        asm volatile("" : "+t"(bandReply) :: "memory");
        const long double band = bandReply * static_cast<long double>(ReadBandScale());
        if (state.offset > band) {
            PublishFloat(state.offset, static_cast<long double>(state.offset) - band);
        } else if (-band > state.offset) {
            PublishFloat(state.offset, band + state.offset);
        } else {
            reinterpret_cast<volatile RawWord*>(&state.offset)->value = 0;
        }
        source = state.Source();
        const void* const record = Table(source)->ReadRecord(source, state.index);
        auto* const collection = *reinterpret_cast<attrib::Collection* const*>(
            static_cast<const unsigned char*>(record) + 4);
        attrib::HandleInit(&state.outer, collection, 0, nullptr);
        state.credits = 1;
        if (state.outer.base == 0) {
            state.outer.base = reinterpret_cast<unsigned>(attrib::DefaultValuePtr(0xfc));
        }
        // Native state0/1 both release outer; state2/3/4 release inner then outer.
        attrib::HandleInit(&state.inner, state.outer.collection, 0, nullptr);
        state.credits = 2;
        if (state.inner.base == 0) {
            state.inner.base = reinterpret_cast<unsigned>(attrib::DefaultValuePtr(0xfc));
        }
        source = state.Source();
        const unsigned char flag = Table(source)->ReadFlag(source, state.index);
        *reinterpret_cast<volatile unsigned char*>(service.originalWord) = flag;
        asm volatile("" ::: "memory");
        attrib::HandleSetCollection(&output->entryCollections[state.lane], state.inner.collection);
        output->entryFlags[state.lane] =
            *reinterpret_cast<volatile unsigned char*>(service.originalWord);
        state.credits = 1;
        attrib::HandleRelease(&state.inner);
        PublishFloat(output->entryLevels[state.lane], state.level);
        source = state.Source();
        PublishFloat(output->entryValue60, Table(source)->ReadValue60(source));
        source = state.Source();
        PublishFloat(output->entryValue5C, Table(source)->ReadValue5C(source));
        source = state.Source();
        long double spread = Table(source)->ReadSpread(source, state.index);
        // Native6945C3 publishes offset while the returned spread remains wide.
        asm volatile("" : "+t"(spread) :: "memory");
        PublishFloat(output->entryPositions[state.lane].offset, state.offset);
        asm volatile("" : "+t"(spread) :: "memory");
        PublishFloat(output->entryPositions[state.lane].spread, -spread);
        source = state.Source();
        PublishFloat(output->entryValues18[state.lane],
                     Table(source)->ReadValue18(source, state.index));
        source = state.Source();
        PublishFloat(output->entryValues28[state.lane],
                     Table(source)->ReadValue28(source, state.index));
        const auto* const table = reinterpret_cast<SoundObject*>(service.car)->table;
        table->PublishEntry(service.car, output, state.index, state.lane);
        state.credits = 0;
        attrib::HandleRelease(&state.outer);
    }
};
}  // namespace

void SoundCar::OnBehaviorChanged(const void* message) {
    unsigned id = *static_cast<const volatile unsigned*>(message);
    asm volatile("" : "+r"(id) :: "memory");
    if (id == *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092C5A0, 0))) {
        rangeSource = FindBinding(behaviorOwner, CodeAddress(0x404020));
        transmissionSource = FindBinding(behaviorOwner, CodeAddress(0x404010));
    } else if (id == *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_009261B8, 0))) {
        controlSource = FindBinding(behaviorOwner, CodeAddress(0x403f90));
    } else if (id == *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092C658, 0))) {
        entrySource = FindBinding(behaviorOwner, CodeAddress(0x404040));
        stateOverride = reinterpret_cast<unsigned>(FindBinding(behaviorOwner, CodeAddress(0x445650)));
    } else if (id == *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092C618, 0))) {
        meterSource = FindBinding(behaviorOwner, CodeAddress(0x405000));
    } else if (id == *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092C5F0, 0))) {
        reinterpret_cast<sim::RegisteredInterface*>(behaviorOwner)->FindAndPublish(
            sim::RegisteredInterface::Kind::VehicleAI, &field_70);
        static_cast<::nfs::sim::RegisteredInterface*>(behaviorOwner)->FindAndPublishKey(
            ::nfs::CodeAddress(0x00403770u), &field_74);
    }
}
void NFS_THISCALL SoundCar::BehaviorChangedEntry(void* self, const void* message) {
    static_cast<SoundCar*>(self)->OnBehaviorChanged(message);
}
void SoundCar::ServiceIncoming(SoundCar* car, volatile unsigned* originalWord) {
    void* initialRange = car->rangeSource;
    // Native69417D holds +60 before loading the true first-formal output word.
    asm volatile("" : "+r"(initialRange) :: "memory");
    auto* output = reinterpret_cast<ServiceOutput*>(*originalWord);
    asm volatile("" : "+r"(output) :: "memory");
    const SoundService service{car, originalWord, output};
    if (initialRange != nullptr && car->transmissionSource != nullptr) {
        service.MapRange(initialRange);
    }
    void* const control = car->controlSource;
    if (control != nullptr) {
        service.CopyControlsAndState(control);
    }
    service.CopyMeter();
    void* source = car->entrySource;
    if (source == nullptr || EntryService::Table(source)->Count(source) == 0) {
        return;
    }
    unsigned index = 0;
    do {
        const unsigned lane = index < 2 ? (index & 1u) : (((~index) & 1u) | 2u);
        EntryService entry{&service, index, lane};
        platform::RunWithRuntimeCleanup(&EntryService::Fill,
                                        &EntryService::ReleaseRemaining, &entry);
        source = car->entrySource;
        ++index;
    } while (index < EntryService::Table(source)->Count(source));
}
__attribute__((naked, noipa)) void NFS_THISCALL SoundCar::ServiceEntry(void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SoundCar::ServiceIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a3f60, nfs::car::SoundCar::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x006a3f60, nfs::car::SoundCar::BehaviorChangedEntry);
NFS_BIND_CODE(0x00694160, nfs::car::SoundCar::ServiceEntry);
NFS_DIAGNOSTIC_CODE(0x00694160, nfs::car::SoundCar::ServiceEntry);
