#include "core/original_data/shared/mixed_record_tokens.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/car/original_data/car_variant_suffixes.h"
#include "game/car/parts/car_part_texture_names.h"
#include "game/runtime/flow/manager.h"
#include "game/world/vehicles/car_texture_usage.h"

#include "core/fill.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::str {
int Format(char* destination, const char* format, ...);
unsigned Hash(const char* text);
unsigned HashSeeded(const char* text, unsigned seed);
}

namespace nfs::world {

// These are the caller's actual cells, not snapshots. Native also uses them
// as hash/pointer scratch during construction and the decal walk.
struct __attribute__((may_alias)) CarTextureUsageArguments {
    volatile unsigned scratch;
    volatile unsigned rideOrRecords;
    volatile unsigned modeOrCursor;
};
struct __attribute__((may_alias)) TemporaryCarTextureArguments {
    unsigned* volatile output;
    volatile int countOrSpinner;
    volatile int capacity;
    void* volatile ride;
};
static_assert(sizeof(CarTextureUsageArguments) == 12);
static_assert(sizeof(TemporaryCarTextureArguments) == 16);

namespace {
template <class T> struct __attribute__((may_alias)) Cell { volatile T value; };
template <class T> T Read(const void* base, unsigned offset) {
    return reinterpret_cast<const Cell<T>*>(
        static_cast<const unsigned char*>(base) + offset)->value;
}
template <class T> T* Pointer(unsigned word) { return reinterpret_cast<T*>(word); }
unsigned Word(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void* Registry() { return Read<void*>(reinterpret_cast<void*>(NFS_AT(bss_009B09D4)), 0); }
using FormatFn = int(char*, const char*, ...);
using HashFn = unsigned(const char*);
using HashOnFn = unsigned(const char*, unsigned);
using PartSeedFn = unsigned NFS_THISCALL(void*);
using AttributeFn = void* NFS_THISCALL(void*, unsigned, int);
using VinylLayerFn = unsigned(void*, unsigned, int);
using VinylSecondFn = unsigned(void*, int);
constexpr auto format = ::nfs::Named<FormatFn>(&::nfs::str::Format);
constexpr auto hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);
constexpr auto hashOn = ::nfs::Named<HashOnFn>(&::nfs::str::HashSeeded);
unsigned PartSeed(void* part) {
    return ::nfs::CodeAt<PartSeedFn>(0x0074d0d0u)(part);
}

struct AppliedTextureBucket {
    const short* entries;
    int count;
    unsigned records;
    static AppliedTextureBucket From(void* registry, unsigned short slot) {
        const short* const entries = Read<const short*>(registry, 0x14) + slot;
        const int count = Read<short>(entries, 0);
        const unsigned records = count > 0 ? Read<unsigned>(registry, 0x1c) : 0;
        return {entries, count, records};
    }
    unsigned Record(int index, unsigned base) const {
        return base + static_cast<unsigned>(Read<short>(entries, 2 + index * 2)) * 8u;
    }
};
struct SpinnerLookup {
    unsigned value;
    bool loadedRecords;
};
SpinnerLookup FindSpinner(void* part) {
    const unsigned key = hash(Text(NFS_AT(rdata_008B4C1C)));
    const unsigned short slot = Read<unsigned short>(part, 0xa);
    if (slot == 0xffffu) return {0, false};
    const AppliedTextureBucket bucket = AppliedTextureBucket::From(Registry(), slot);
    if (bucket.count <= 0) return {0, false};
    for (int index = 0; index < bucket.count; ++index) {
        const unsigned record = bucket.Record(index, bucket.records);
        if (key == 0 || Read<unsigned>(Pointer<void>(record), 0) == key) {
            return {record != 0 ? Read<unsigned>(Pointer<void>(record), 4) : 0, true};
        }
    }
    return {0, true};
}
unsigned SkinName(void* ride) {
    const unsigned skin = Read<unsigned>(ride, 0x3c);
    if (skin != 0) return skin;
    void* const part = Read<void*>(ride, 0x178);
    return part != nullptr ? PartSeed(part) : 0;
}

class TemporaryReferences {
public:
    explicit TemporaryReferences(TemporaryCarTextureArguments& cells)
        : cells_(cells), output_(cells.output), initialRide_(cells.ride) {}
    int Collect() {
        AppendVinyl();
        AppendWheel();
        AppendSpinner();
        return count_;
    }
private:
    void Append(unsigned value) {
        count_ += CarTextureUsage::AppendUniqueDelta(output_, count_, cells_.capacity, value);
    }
    void AppendVinyl() {
        void* const vinyl = Read<void*>(initialRide_, 0x17c);
        if (vinyl == nullptr) { count_ = cells_.countOrSpinner; return; }
        const int slot = Read<signed char>(initialRide_, 7);
        const unsigned identifier = Read<unsigned>(initialRide_, 0);
        const unsigned first = ::nfs::CodeAt<VinylLayerFn>(0x007493a0u)(vinyl, identifier, slot);
        const unsigned second = ::nfs::CodeAt<VinylSecondFn>(0x00749460u)(initialRide_, 0);
        count_ = cells_.countOrSpinner;
        if (first != 0) Append(first);
        if (second != 0) Append(second);
    }
    void AppendWheel() {
        void* part = Read<void*>(initialRide_, 0x150);
        const unsigned wheel = part != nullptr
            ? hashOn(Text(NFS_AT(wheelTextureSuffix)), PartSeed(part)) : 0;
        part = Read<void*>(initialRide_, 0x150);
        const unsigned mask = part != nullptr
            ? hashOn(Text(NFS_AT(wheelInnerMaskTextureSuffix)), PartSeed(part)) : 0;
        if (wheel != 0 && mask != 0) { Append(wheel); Append(mask); }
    }
    void AppendSpinner() {
        void* part = Read<void*>(initialRide_, 0x150);
        unsigned spinner = 0;
        if (part != nullptr) {
            spinner = FindSpinner(part).value;
            output_ = cells_.output;
        }
        void* const currentRide = cells_.ride;
        part = Read<void*>(currentRide, 0x150);
        cells_.countOrSpinner = static_cast<int>(spinner);
        unsigned mask = 0;
        if (part != nullptr) {
            const SpinnerLookup again = FindSpinner(part);
            if (again.loadedRecords) spinner = static_cast<unsigned>(cells_.countOrSpinner);
            if (again.value != 0) mask = hashOn(Text(NFS_AT(carVinylMaskSuffix)), again.value);
            output_ = cells_.output;
        }
        if (spinner != 0 && mask != 0) { Append(spinner); Append(mask); }
    }
    TemporaryCarTextureArguments& cells_;
    unsigned* output_;
    void* initialRide_;
    int count_;
};

class UsageBuilder {
public:
    explicit UsageBuilder(CarTextureUsageArguments& cells)
        : cells(cells) {
        // The registry and ride are held before the output record is cleared.
        const unsigned types = Read<unsigned>(reinterpret_cast<void*>(NFS_AT(bss_009B09D8)), 0);
        ride = Pointer<void>(cells.rideOrRecords);
        const int identifier = Read<int>(ride, 0);
        base = Pointer<const char>(types + static_cast<unsigned>(identifier) * 0xd0u + 0x10u);
        info = Pointer<CarTextureUsageRecord>(cells.scratch);
        asm volatile("" : "+r"(base) : : "memory");
    }
    void Build() {
        ResetAndPublishSkin();
        AppendInitialReferences();
        BuildLightVariants();
        AppendBodyGroups();
        AppendEnvironmentAndTyres();
        AppendDecals();
        info->permanentCount = used;
        info->temporaryCount = temporary;
    }
private:
    void Add(unsigned value) {
        used += CarTextureUsage::AppendUniqueDelta(info->permanent, used,
                                                   CarTextureUsageRecord::kCapacity, value);
    }
    void ResetAndPublishSkin();
    void AppendInitialReferences();
    void BuildLightVariants();
    void AppendBodyGroups();
    void AppendEnvironmentAndTyres();
    void AppendDecals();
    CarTextureUsageArguments& cells;
    CarTextureUsageRecord* info;
    void* ride;
    const char* base;
    unsigned initialSkin = 0;
    int used = 0;
    int temporary = 0;
    char buffer[64];
};

void UsageBuilder::ResetAndPublishSkin() {
    ::nfs::FillWords(info, 0u, 0xe0u);
    format(buffer, Text(NFS_AT(rdata_008B5048)), base);
    info->skinBase = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B503C)), base);
    info->skinNormal = hash(buffer);
    info->hash_2c8 = hash(Text(NFS_AT(rdata_008B502C)));

    void* const wheel = Read<void*>(ride, 0x150);
    unsigned spinner = 0u;
    if (wheel != nullptr) {
        info->wheel =
            hashOn(Text(NFS_AT(wheelTextureSuffix)), PartSeed(wheel));
        const unsigned key = hash(Text(NFS_AT(rdata_008B4C1C)));
        void* const record =
            ::nfs::CodeAt<AttributeFn>(0x00739730u)(wheel, key, 0);
        if (record != nullptr) {
            spinner = Read<unsigned>(record, 0x4);
        }
    } else {
        info->wheel = 0u;
    }
    info->spinner = spinner;
    info->hash_2d8 = hash(Text(NFS_AT(rdata_008B5014)));
    info->hash_2dc = hash(Text(NFS_AT(rdata_008B5008)));

    unsigned roof;
    if (Read<unsigned>(ride, 0x3c) != 0u) {
        info->skin = Read<unsigned>(ride, 0x3c);
        info->wheelOverride = Read<unsigned>(ride, 0x40);
        info->spinnerOverride = Read<unsigned>(ride, 0x44);
        info->skinName = SkinName(ride);
        roof = SkinName(ride);
    } else {
        roof = info->skinBase;
        info->skin = roof;
        info->skinName = roof;
        info->wheelOverride = 0u;
        info->spinnerOverride = 0u;
    }
    info->roof = roof;
    initialSkin = info->skin;
    info->skinSecondary = 0u;
    info->skinCopy = initialSkin;
}

void UsageBuilder::AppendInitialReferences() {
    const unsigned skin = initialSkin;
    const unsigned composite = Read<unsigned>(ride, 0x3c);
    if (composite != 0u) {
        used = CarTextureUsage::AppendUniqueDelta(info->permanent, 0, CarTextureUsageRecord::kCapacity, composite);
    } else {
        if (skin != 0u) {
            used = CarTextureUsage::AppendUniqueDelta(info->permanent, 0, CarTextureUsageRecord::kCapacity, skin);
        }
        const unsigned skin_b = info->skinSecondary;
        if (skin_b != 0u) {
            used += CarTextureUsage::AppendUniqueDelta(info->permanent, used, CarTextureUsageRecord::kCapacity, skin_b);
        }
    }
    unsigned wheel_hash = Read<unsigned>(ride, 0x40);
    if (wheel_hash == 0u) {
        wheel_hash = info->wheelOverride;
    }
    if (wheel_hash != 0u) {
        used += CarTextureUsage::AppendUniqueDelta(info->permanent, used, CarTextureUsageRecord::kCapacity, wheel_hash);
    }
    unsigned spinner_hash = Read<unsigned>(ride, 0x44);
    if (spinner_hash == 0u) {
        spinner_hash = info->spinnerOverride;
    }
    if (spinner_hash != 0u) {
        used += CarTextureUsage::AppendUniqueDelta(info->permanent, used, CarTextureUsageRecord::kCapacity, spinner_hash);
    }

    temporary = CarTextureUsage::AppendTemporaryReferences(
        const_cast<unsigned*>(info->temporary), 0, CarTextureUsageRecord::kCapacity, ride);

    format(buffer, Text(NFS_AT(rdata_008B4FFC)), base);
    const unsigned skin2 = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4FF0)), base);
    cells.scratch = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4FE4)), base);
    const unsigned skin4 = hash(buffer);
    Add(skin2);
    Add(cells.scratch);
    Add(skin4);
}

void UsageBuilder::BuildLightVariants() {
    ride = Pointer<void>(cells.rideOrRecords);
    void* const headlight = Read<void*>(ride, 0x148);
    void* const brakelight = Read<void*>(ride, 0x14c);
    cells.scratch = Word(headlight);
    format(buffer, Text(NFS_AT(rdata_008B4FD0)), base);
    unsigned head = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4FBC)), base);
    unsigned brake = hash(buffer);
    void* const currentHeadlight = Pointer<void>(cells.scratch);
    if (currentHeadlight != nullptr && PartSeed(currentHeadlight) != 0u) {
        head = PartSeed(Pointer<void>(cells.scratch));
    }
    if (brakelight != nullptr && PartSeed(brakelight) != 0u) {
        brake = PartSeed(brakelight);
    }

    info->hash_2e4 = hash(Text(NFS_AT(rdata_008B4FAC)));
    info->hash_2e8 = hash(Text(NFS_AT(rdata_008B4F9C)));
    info->hash_2f8 = hash(Text(NFS_AT(rdata_008B4F84)));
    info->hash_2fc = hash(Text(NFS_AT(rdata_008B4F6C)));
    info->hash_2ec = hash(Text(NFS_AT(rdata_008B4F5C)));
    info->hash_2f0 = hash(Text(NFS_AT(rdata_008B4F48)));
    info->hash_2f4 = hash(Text(NFS_AT(rdata_008B4F34)));
    info->hash_300 = hash(Text(NFS_AT(rdata_008B4F1C)));
    info->hash_304 = hash(Text(NFS_AT(rdata_008B4F04)));
    info->hash_308 = hash(Text(NFS_AT(rdata_008B4EEC)));
    info->hash_30c = 0u;

    info->headlight[0] = hashOn(Text(NFS_AT(rdata_008B4EE4)), head);
    info->headlight[1] = hashOn(Text(NFS_AT(rdata_008B4EE0)), head);
    info->headlight[2] = hashOn(Text(NFS_AT(rdata_008B4ED4)), head);
    info->headlight[3] = hashOn(Text(NFS_AT(rdata_008B4EC8)), head);
    info->headlight[4] = hashOn(Text(NFS_AT(rdata_008B4EBC)), head);
    info->headlight[5] = hashOn(Text(NFS_AT(rdata_008B4EAC)), head);
    info->brakelight[0] = hashOn(Text(NFS_AT(rdata_008B4EE4)), brake);
    info->brakelight[1] = hashOn(Text(NFS_AT(rdata_008B4EE0)), brake);
    info->brakelight[2] = hashOn(Text(NFS_AT(rdata_008B4ED4)), brake);
    info->brakelight[3] = hashOn(Text(NFS_AT(rdata_008B4EC8)), brake);
    info->brakelight[4] = hashOn(Text(NFS_AT(rdata_008B4EBC)), brake);
    info->brakelight[5] = hashOn(Text(NFS_AT(rdata_008B4EAC)), brake);
    info->hash_370 = 0u;
    info->hash_374 = 0u;
    info->hash_378 = 0u;

    Add(info->headlight[0]);
    Add(info->headlight[1]);
    Add(info->headlight[3]);
    Add(info->headlight[4]);
    Add(info->brakelight[0]);
    Add(info->brakelight[1]);
    Add(info->brakelight[3]);
    Add(info->brakelight[4]);
}

void UsageBuilder::AppendBodyGroups() {
    format(buffer, Text(NFS_AT(rdata_008B4EA4)), base);
    const unsigned misc = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E98)), base);
    const unsigned misc_n = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E8C)), base);
    const unsigned interior = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E7C)), base);
    const unsigned interior_n = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E70)), base);
    cells.scratch = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E60)), base);
    const unsigned badging_n = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E54)), base);
    const unsigned driver = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E48)), base);
    const unsigned engine = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E38)), base);
    const unsigned badging_eu = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4E24)), base);
    info->hash_31c = hash(buffer);
    info->badging = cells.scratch;

    Add(misc);
    Add(misc_n);
    Add(interior);
    Add(interior_n);
    Add(driver);
    Add(engine);
    Add(cells.scratch);
    Add(badging_n);
    Add(badging_eu);
}

void UsageBuilder::AppendEnvironmentAndTyres() {
    format(buffer, Text(NFS_AT(rdata_008B4E14)), base);
    Add(hash(buffer));
    format(buffer, Text(NFS_AT(rdata_008B4E04)), base);
    Add(hash(buffer));
    format(buffer, Text(NFS_AT(rdata_008B4DFC)), base);
    Add(hash(buffer));

    if (Read<int>(reinterpret_cast<void*>(NFS_AT(publishedGameFlow)), 0x20) != 6) {
        used += CarTextureUsage::AppendUniqueDelta(info->permanent, used, CarTextureUsageRecord::kCapacity,
                    hash(Text(NFS_AT(rdata_008B4DF0))));
    }

    format(buffer, Text(NFS_AT(rdata_008B4DE4)), base,
           Text(cells.modeOrCursor != 0 ? ::nfs::Opaque(NFS_AT(sharedFrontEndToken))
                                     : ::nfs::Opaque(NFS_AT(sharedInGameToken))));
    const unsigned shadow = hash(buffer);
    info->shadow = shadow;
    Add(shadow);

    format(buffer, Text(NFS_AT(rdata_008B4DDC)), base);
    Add(hash(buffer));

    format(buffer, Text(NFS_AT(rdata_008B4DD4)), base);
    info->tyre = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4DC8)), base);
    const unsigned tire_n = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4DC0)), base);
    info->rim = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4DB4)), base);
    info->rimBlur = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4DA8)), base);
    cells.scratch = hash(buffer);
    format(buffer, Text(NFS_AT(rdata_008B4D9C)), base);
    const unsigned tread_n = hash(buffer);

    Add(info->tyre);
    Add(info->rim);
    Add(info->rimBlur);
    Add(tire_n);
    Add(cells.scratch);
    Add(tread_n);
}
// The two model gates intentionally share a bucket and record base. The
// physical ride argument becomes record-base/count scratch between them.
bool ModelHasDecalAttributes(void* part, unsigned sizeKey, unsigned shapeKey,
                             CarTextureUsageArguments& cells) {
    const unsigned short slot = Read<unsigned short>(part, 0xa);
    if (slot == 0xffffu) return false;
    void* const registry = Registry();
    const short* const bucket = Read<const short*>(registry, 0x14) + slot;
    const int sizeCount = Read<short>(bucket, 0);
    cells.modeOrCursor = Word(bucket);
    if (sizeCount <= 0) return false;
    unsigned records = Read<unsigned>(registry, 0x1c);
    cells.rideOrRecords = records;
    unsigned found = 0;
    for (int index = 0; index < sizeCount; ++index) {
        if (index != 0) records = cells.rideOrRecords;
        const int recordIndex = Read<short>(bucket, 2 + index * 2);
        const unsigned candidate = records + static_cast<unsigned>(recordIndex) * 8u;
        if (sizeKey == 0 || Read<unsigned>(Pointer<void>(candidate), 0) == sizeKey) {
            found = candidate;
            if (sizeKey != 0) records = cells.rideOrRecords;
            break;
        }
    }
    if (found == 0) return false;
    const short* const shapeBucket = Pointer<const short>(cells.modeOrCursor);
    const int shapeCount = Read<short>(shapeBucket, 0);
    cells.rideOrRecords = static_cast<unsigned>(shapeCount);
    if (shapeCount <= 0) return false;
    int index = 0;
    do {
        const int recordIndex = Read<short>(shapeBucket, 2 + index * 2);
        const unsigned candidate = records + static_cast<unsigned>(recordIndex) * 8u;
        if (shapeKey == 0 || Read<unsigned>(Pointer<void>(candidate), 0) == shapeKey)
            return candidate != 0;
        ++index;
    } while (index < static_cast<int>(cells.rideOrRecords));
    return false;
}
unsigned DecalTextureName(void* texture, CarTextureUsageArguments& cells) {
    const unsigned key = hash(Text(NFS_AT(nameFieldToken)));
    const unsigned short slot = Read<unsigned short>(texture, 0xa);
    if (slot == 0xffffu) return 0;
    const short* const bucket = Read<const short*>(Registry(), 0x14) + slot;
    const int count = Read<short>(bucket, 0);
    if (count <= 0) return 0;
    // NAME uses a fresh global here; SIZE/SHAPE above use their held registry.
    cells.rideOrRecords = Read<unsigned>(Registry(), 0x1c);
    for (int index = 0; index < count; ++index) {
        const int recordIndex = Read<short>(bucket, 2 + index * 2);
        const unsigned records = cells.rideOrRecords;
        const unsigned candidate = records + static_cast<unsigned>(recordIndex) * 8u;
        if (key == 0 || Read<unsigned>(Pointer<void>(candidate), 0) == key)
            return candidate != 0 ? Read<unsigned>(Pointer<void>(candidate), 4) : 0;
    }
    return 0;
}
void UsageBuilder::AppendDecals() {
    const unsigned size = hash(Text(NFS_AT(sizeFieldToken)));
    const unsigned shapeKey = hash(Text(NFS_AT(shapeFieldToken)));
    hash(Text(NFS_AT(rdata_008B4CEC)));
    hash(Text(NFS_AT(rdata_008B4CE4)));
    hash(Text(NFS_AT(rdata_008B4CDC)));
    const unsigned square = hash(Text(NFS_AT(rdata_008B4CD4)));
    const unsigned rectangle = hash(Text(NFS_AT(rdata_008B4CCC)));
    const unsigned wide = hash(Text(NFS_AT(rdata_008B4CC4)));
    const unsigned currentRide = cells.rideOrRecords;
    cells.scratch = currentRide + 0x160u;
    unsigned textureRow = currentRide + 0x194u;
    for (int model = 0; model < 6; ++model) {
        void* const part = Read<void*>(Pointer<void>(cells.scratch), 0);
        if (part != nullptr && ModelHasDecalAttributes(part, size, shapeKey, cells)) {
            void* const currentPart = Read<void*>(Pointer<void>(cells.scratch), 0);
            void* const attribute = ::nfs::CodeAt<AttributeFn>(0x00739730u)(currentPart, shapeKey, 0);
            const unsigned shape = attribute != nullptr ? Read<unsigned>(attribute, 4) : 0;
            cells.modeOrCursor = textureRow;
            for (int textureIndex = 0; textureIndex < 8; ++textureIndex) {
                void* const texture = Read<void*>(Pointer<void>(cells.modeOrCursor), 0);
                if (texture != nullptr) {
                    unsigned name = DecalTextureName(texture, cells);
                    if (shape == square) name = hashOn(Text(NFS_AT(rdata_008B4CB4)), name);
                    else if (shape == rectangle) name = hashOn(Text(NFS_AT(rdata_008B4CAC)), name);
                    else if (shape == wide) name = hashOn(Text(NFS_AT(rdata_008B4CA4)), name);
                    Add(name);
                }
                cells.modeOrCursor = cells.modeOrCursor + 4u;
            }
        }
        cells.scratch = cells.scratch + 4u;
        textureRow += 0x20u;
    }
}
}  // namespace

int CarTextureUsage::AppendUniqueDelta(volatile unsigned* output, int count,
                                       int capacity, unsigned value) {
    // This guard is the existing game policy, including malformed inputs.
    if (count < 0 || capacity < 0 || count >= capacity || value == 0) return 0;
    for (int index = 0; index < count; ++index) {
        if (output[index] == value) return 0;
    }
    output[count] = value;
    return 1;
}
void CarTextureUsage::BuildForRide(CarTextureUsageRecord*, void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&CarTextureUsage::BuildBorrowed) : "memory");
}
void CarTextureUsage::BuildBorrowed(CarTextureUsageArguments* arguments) {
    UsageBuilder(*arguments).Build();
}
int CarTextureUsage::AppendTemporaryReferences(unsigned*, int, int, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&CarTextureUsage::AppendTemporaryBorrowed) : "memory");
}
int CarTextureUsage::AppendTemporaryBorrowed(TemporaryCarTextureArguments* arguments) {
    return TemporaryReferences(*arguments).Collect();
}
}  // namespace nfs::world
