#pragma once
#include "core/original.h"

namespace nfs::video {
#if defined(__x86_64__)
struct SubtitleRecord {
    unsigned words[13];
};
struct SubtitleRecordTable {
    SubtitleRecord* records;
    unsigned count;
};
struct SubtitlePlayback {
    SubtitleRecordTable* timeline;
    unsigned frame;
    float position;
    unsigned useFrame;
};
#endif
// Sorted 0x34-byte subtitle records. The frame key occupies word five;
// the array allocation has a count word immediately before its first record.
class SubtitleTimeline final {
public:
#if defined(__x86_64__)
    static SubtitleRecord* Find(SubtitleRecordTable& table, unsigned frameKey);
    static SubtitleRecord* RecordAt(SubtitleRecordTable& table, unsigned index);
    static SubtitleRecord* CurrentRecord(const SubtitlePlayback& player);
#else
    static void* NFS_THISCALL Clear(void* table);
    static void* NFS_THISCALL RecordAt(void* table, unsigned index);
    static void* NFS_THISCALL Find(void* table, unsigned frameKey);
    static unsigned NFS_THISCALL Release(void* table);
    static void* NFS_THISCALL DeleteRecordBlock(void* records, unsigned flags);
    static void* NFS_THISCALL CurrentRecord(void* player);
private:
    static void* LookupIncoming(unsigned table, volatile unsigned* frame);
    static unsigned long long SearchIncoming(volatile unsigned* frame,
        unsigned table, unsigned savedEbx, unsigned savedEsi, unsigned savedEdi);
#endif
};
} // namespace nfs::video
