#pragma once

namespace nfs::render {

struct EffectDrawRecord;

// Orders the pending effect records and submits them at pass boundaries.
class EffectDrawQueue {
public:
    static void AppendIndexed(void* geometry, void* material, unsigned flags,
        void* shader, void* transform, void* lightContext, void* lightmap,
        void* attachment, void* const* textures, char sortFlag);
    static void AppendIndexedFromTextures(void* geometry, void* material,
        unsigned flags, void* shader, void* const* textures, void* transform,
        void* lightContext, void* lightmap, void* attachment);
    static void AppendImmediate(void* geometry, unsigned flags, void* shader,
        void* transform, void* binding14, void* binding18,
        void* const* textures, char sortFlag);
    static void AppendImmediateWithTexture(void* geometry, unsigned flags,
        void* shader, void* texture, void* transform,
        void* binding14, void* binding18);
    static int BoundsDepthKey(int skip, const float* box, const void* frame);
    static void SortAndFlush();
    static void NotifyAndFlush(void* owner);
    static void Flush();
    static void DrawPending();
    static int PendingRecordCount();
    static void ResetBatchMarker();
    static void PrepareStorage();
    static void ReleaseStorage();

private:
    struct Counts {
        int batches;
        int weight;
        int records;
    };
    // The reserve routine uses the original 32-bit vector layout.
    struct SortKeyStorage {
        unsigned reserved;
        unsigned char* begin;
        unsigned char* end;
        unsigned char* capacityEnd;
    };

    static constexpr int RecordCapacity = 4096;
    static int batchMarker_;
    static Counts pendingCounts_;
    static SortKeyStorage sortKeys_;
    static EffectDrawRecord* Records();
    static int& BatchMarker() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return batchMarker_;
#else
        return *reinterpret_cast<int*>(0x008fae70u);
#endif
    }
    static Counts& PendingCounts() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return pendingCounts_;
#else
        return *reinterpret_cast<Counts*>(0x00982cd4u);
#endif
    }
    static SortKeyStorage& SortKeys() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return sortKeys_;
#else
        return *reinterpret_cast<SortKeyStorage*>(0x009877b0u);
#endif
    }
    static void PublishKey(void* record, unsigned key);
    static void CountBatch();
};

}  // namespace nfs::render
