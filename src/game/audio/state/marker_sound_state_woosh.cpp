#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/triggers/world_publication.h"
#include "game/sim/interface_list_storage.h"
#include "game/audio/state/marker_sound_state_manager.h"
#include "game/memory/legacy/memory.h"
#include "game/containers/vector_storage.h"
#include "platform/runtime_cleanup.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::render {
void TestWoosh_4e5da0(void* object, int index);
}
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}

namespace nfs::audio {
namespace {

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}

struct ScanPoint {
    float coordinates[3];
};
static_assert(sizeof(ScanPoint) == 12);

// Only the existing vector ABI is described here. No frame or manager overlay
// is inferred from this temporary collection's allocator and three pointers.
struct TriggerCollection {
    unsigned allocator;
    containers::VectorStorage storage;
};
static_assert(offsetof(TriggerCollection, storage) == 4);
static_assert(sizeof(TriggerCollection) == 16);

struct NearbySmackables {
    ScanPoint point;
    TriggerCollection matches;
    unsigned char* volatile attributeRecord;
    unsigned sourceIndex;
    volatile int cleanupState;
};

using ReserveTriggers = void NFS_THISCALL(TriggerCollection*, unsigned);
using GatherTriggers = void NFS_THISCALL(void*, const float*, float,
                                        TriggerCollection*);
using ReadAttribute = unsigned char NFS_THISCALL(void*, unsigned,
                                                unsigned char* volatile*);
using IsUnavailable = unsigned char NFS_THISCALL(void*);

// The sign change is an x87 operation followed by its native FSTP32. Raw x/z
// copies and the level comparison remain in the observed order around it.
bool ReadPointAndThreshold(unsigned offset, unsigned index, ScanPoint& point) {
    unsigned char active;
    const volatile float& sourceY = *reinterpret_cast<const volatile float*>(
        NFS_AT(bss_00914560, offset + 4u));
    const volatile unsigned& sourceX = *reinterpret_cast<const volatile unsigned*>(
        NFS_AT(bss_00914560, offset));
    const volatile unsigned& sourceZ = *reinterpret_cast<const volatile unsigned*>(
        NFS_AT(bss_00914560, offset + 8u));
    const volatile float& level = *reinterpret_cast<const volatile float*>(
        NFS_AT(bss_009142C8, index * 4u));
    const volatile float& limit = *reinterpret_cast<const volatile float*>(
        NFS_AT(earlySharedFloatTen));
    asm volatile(
        "flds %[sourceY]\n\t"
        "movl %[sourceX],%%eax\n\t"
        "movl %[sourceZ],%%edx\n\t"
        "fchs\n\t"
        "fstps %[x]\n\t"
        "movl %%eax,%[z]\n\t"
        "flds %[level]\n\t"
        "movl %%edx,%[y]\n\t"
        "fcomps %[limit]\n\t"
        "fnstsw %%ax\n\t"
        "test $5,%%ah\n\t"
        "setp %[active]"
        : [x] "=m"(point.coordinates[0]), [y] "=m"(point.coordinates[1]),
          [z] "=m"(point.coordinates[2]),
          [active] "=qm"(active)
        : [sourceY] "m"(sourceY), [sourceX] "m"(sourceX),
          [sourceZ] "m"(sourceZ), [level] "m"(level),
          [limit] "m"(limit)
        : "eax", "edx", "cc", "memory", "st");
    return active != 0;
}

bool ResolveTriggerObject(NearbySmackables& scan, void* trigger, void*& object) {
    if (CodeAt<ReadAttribute>(0x00766930u)(trigger, 0xeb626f77u,
                                         &scan.attributeRecord) == 0)
        return false;
    const unsigned record = reinterpret_cast<unsigned>(scan.attributeRecord);
    const unsigned offset = ReadWord(record + 8u);
    const unsigned key = ReadWord(record + offset + 0x10u);
    object = nullptr;
    if (key != 0) {
        // Native loads count before the table and performs the LEA in 32 bits.
        const unsigned count = ReadWord(NFS_AT(carModelIdRegistry, 0xcu));
        const unsigned table = ReadWord(NFS_AT(carModelIdRegistry, 4u));
        void* const pair = stl::FindPairByKey_5d51f0(
            reinterpret_cast<const void*>(table),
            reinterpret_cast<const void*>(table + count * 8u), key);
        if (pair != nullptr)
            object = reinterpret_cast<void*>(ReadWord(
                reinterpret_cast<unsigned>(pair) + 4u));
    }
    return true;
}

// FuncInfo8D010C maps both live states directly to -1. Its actions86DDC0 and
// 86DDC8 dispatch4F4C10/4F4C50 on this same collection; both existing entries
// apply VectorStorage::Release(2,nullptr) to the subobject at+4.
__attribute__((noipa, force_align_arg_pointer))
void CleanupNearbyTriggers(void* payload) {
    auto& scan = *static_cast<NearbySmackables*>(payload);
    if (scan.cleanupState < 0) return;
    scan.cleanupState = -1;
    scan.matches.storage.Release(2, nullptr);
}

void ReleaseNearbyTriggersNormally(NearbySmackables& scan, void* first) {
    auto& storage = static_cast<volatile containers::VectorStorage&>(
        scan.matches.storage);
    scan.cleanupState = -1;
    if (first != nullptr) {
        const unsigned end = reinterpret_cast<unsigned>(storage.end);
        // Native SAR2/SHL2 retains the same low32 bits as clearing bits0..1.
        const unsigned bytes = (end - reinterpret_cast<unsigned>(first)) & ~3u;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, first, bytes, nullptr);
    }
    storage.first = nullptr;
    storage.last = nullptr;
    storage.end = nullptr;
}

__attribute__((noipa, force_align_arg_pointer))
void CollectAndTestNearbyTriggers(void* payload) {
    auto& scan = *static_cast<NearbySmackables*>(payload);
    scan.cleanupState = 0;
    CodeAt<ReserveTriggers>(0x004f9e40u)(&scan.matches, 0x80u);
    void* const triggerManager = reinterpret_cast<void*>(
        ReadWord(NFS_AT(publishedWorldTriggerManager)));
    scan.cleanupState = 1;
    CodeAt<GatherTriggers>(0x00784c50u)(
        triggerManager,
        scan.point.coordinates, 20.0f, &scan.matches);

    auto& storage = static_cast<volatile containers::VectorStorage&>(
        scan.matches.storage);
    void* first = storage.first;
    unsigned cursor = reinterpret_cast<unsigned>(first);
    unsigned last = reinterpret_cast<unsigned>(storage.last);
    if (cursor != last) {
        do {
            void* const trigger = reinterpret_cast<void*>(ReadWord(cursor));
            void* object;
            // Successful queries still test a null resolved object, as native does.
            if (ResolveTriggerObject(scan, trigger, object)) {
                const unsigned table = ReadWord(reinterpret_cast<unsigned>(object));
                auto* const unavailable = reinterpret_cast<IsUnavailable*>(
                    ReadWord(table + 0x24u));
                if (unavailable(object) == 0)
                    render::TestWoosh_4e5da0(object,
                        __builtin_bit_cast(int, scan.sourceIndex));
            }
            last = reinterpret_cast<unsigned>(storage.last);
            cursor += 4u;
        } while (cursor != last);
        first = storage.first;
    }
    ReleaseNearbyTriggersNormally(scan, first);
}

}  // namespace

__attribute__((noipa, force_align_arg_pointer))
void MarkerSoundStateManager::ScanNearbySmackables() {
    const int count = __builtin_bit_cast(int, ReadWord(NFS_AT(data_008EF998)));
    NearbySmackables scan;
    unsigned offset = 0;
    for (int index = 0; index < count; ++index, offset += 16u) {
        if (!ReadPointAndThreshold(offset, static_cast<unsigned>(index), scan.point))
            continue;
        scan.sourceIndex = static_cast<unsigned>(index);
        auto& storage = static_cast<volatile containers::VectorStorage&>(
            scan.matches.storage);
        storage.first = nullptr;
        storage.last = nullptr;
        storage.end = nullptr;
        scan.cleanupState = -1;
        platform::RunWithRuntimeCleanup(CollectAndTestNearbyTriggers,
                                       CleanupNearbyTriggers, &scan);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004fa1a0, nfs::audio::MarkerSoundStateManager::ScanNearbySmackables);
NFS_DIAGNOSTIC_CODE(0x004fa1a0, nfs::audio::MarkerSoundStateManager::ScanNearbySmackables);
