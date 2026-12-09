#pragma once
#include <cstddef>
#include <cstdint>

namespace nfs::containers {
// The native hidden result contains the half-open equal run. Each ordering
// provider keeps its original publication order and moves whole records.
struct __attribute__((may_alias)) PartitionRun {
    std::uintptr_t volatile first;
    std::uintptr_t volatile last;
};
static_assert(sizeof(PartitionRun) == 8);
static_assert(offsetof(PartitionRun, last) == 4);

// Shared entry points to the existing ordering kernels, implemented beside
// those kernels. The caller owns result and both range bounds; no allocation
// or ownership transfer is introduced. Partition replies echo result in EAX.
class KeyPartition {
public:
    static PartitionRun* Resolvers(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* Builtins(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* SharedBlocks(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* TypeHandlers(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* AudioEffects(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* GameplayEntries(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* GameplayKeys(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* GameplayRecords(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* EffectDrawRecords(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* RequestWords(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* PursuitWords(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    static PartitionRun* Relocations(PartitionRun* result, unsigned char* first,
                                        unsigned char* last);
    // These insertion ranges use the shared-block and unsigned 64-bit key
    // policies respectively. Their callers discard the native EAX residue.
    static void InsertSharedBlocks(unsigned char* first, unsigned char* last);
    static void InsertEffectDrawRecords(unsigned char* first, unsigned char* last);
};
}  // namespace nfs::containers
