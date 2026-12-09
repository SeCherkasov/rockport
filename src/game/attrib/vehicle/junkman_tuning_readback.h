#pragma once

#include "core/original.h"

namespace nfs::frontend { struct CarCustomizeManager; }

namespace nfs::attrib {
struct CollectionHandle;

// Read the seven upgrade shares into the record's three tuning bounds.
// The output and selected-component argument cells remain borrowed across
// callbacks that precede their native reads.
class JunkmanTuningReadback final {
public:
    static bool __attribute__((naked)) Blend(CollectionHandle* handle, float* output);
    static float NFS_THISCALL __attribute__((naked)) ReadComponent(
        frontend::CarCustomizeManager* manager, unsigned which, unsigned char direct);

private:
    struct BlendState;
    struct ComponentQuery;
    static bool BlendArguments(volatile unsigned* arguments);
    static bool ReadBounds(BlendState& state);
    static void BeginAccumulation(BlendState& state);
    static void AccumulateSlots(BlendState& state);
    static void NormalizeColumns(BlendState& state);
    static void ApplyInstalledCorrection(BlendState& state);
    static void PublishTriple(BlendState& state);
    static float ComponentArguments(frontend::CarCustomizeManager* manager,
                                    volatile unsigned* arguments);
    static void ReadComponentTriple(void* payload);
    static void ReleaseComponentOnUnwind(void* payload);
    static void AskForCollection(ComponentQuery& query);
};
}  // namespace nfs::attrib
