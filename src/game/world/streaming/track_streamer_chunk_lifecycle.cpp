#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamersection.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/streaming/track_streamer_loading_lifetime.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <cstdlib>

namespace nfs::world {
namespace {
template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

// `mov ecx,0x17; rep movs` -- 0x17 words, that is one whole 0x5C-byte record.
// Written as the string operation the original uses and not as a loop: at -O3
// a loop turns into `memcpy`, and the original makes no call there.
inline void CopyRecord(void* destination, const void* source) {
    void* to = destination;
    const void* from = source;
    unsigned count = 0x17u;
    __asm__ __volatile__("rep movsl"
                         : "+D"(to), "+S"(from), "+c"(count)
                         :
                         : "memory");
}

// The record table of the reader is searched by the 16-bit key at +8 of a
// record; records are 0x5C bytes apart and there are `[self+4]` of them.
// The original re-reads the count inside the loop on every turn, so the search
// here does the same. Nothing found answers null, and the original then goes on
// to use that null. The loader now validates its keys before publication and
// terminates on an unexpected post-publication key loss.
unsigned char* FindRecord(const unsigned char* self, unsigned short key) {
    const auto* const obj = reinterpret_cast<const TrackStreamer*>(self);
    if (obj->field_4 <= 0) {
        return nullptr;
    }
    unsigned char* probe = obj->field_0;
    int index = 0;
    for (;;) {
        if (Read<unsigned short>(probe, offsetof(TrackStreamerSectionPrefix, identifier)) == key) {
            return probe;
        }
        ++index;
        probe += 0x5c;
        if (index >= obj->field_4) {
            return nullptr;
        }
    }
}


// Validate and publish the section table before restoring pending records.
int LoadSectionTable(TrackStreamer* self, unsigned char* reader,
                     unsigned char* payload, unsigned length) {
    auto* const obj = static_cast<TrackStreamer*>(self);
    const int pendingCount = obj->field_6c4;
    const int liveCount = obj->field_2c0;
    if (static_cast<unsigned>(pendingCount) > kTrackPendingCapacity ||
        !TrackLiveCountValid(liveCount) ||
        static_cast<unsigned>(pendingCount) >
            kTrackLiveCapacity - static_cast<unsigned>(liveCount)) {
        return 0;
    }
    const unsigned records = length / 0x5cu;
    for (int i = 0; i < pendingCount; ++i) {
        const auto* pending = reinterpret_cast<const unsigned char*>(
            obj->field_6c8) + static_cast<unsigned>(i) * 0x5cu;
        const unsigned short key = Read<unsigned short>(pending, 8);
        unsigned j = 0;
        while (j < records && Read<unsigned short>(payload + j * 0x5cu, 8) != key) {
            ++j;
        }
        if (j == records) {
            return 0;
        }
    }
    obj->field_0 = payload;
    obj->field_4 = static_cast<int>(length / 0x5cu);

    if (Read<int>(reader, offsetof(TrackStreamer, field_6c4)) > 0) {
        unsigned char* pending = reinterpret_cast<unsigned char*>(obj->field_6c8);
        int index = 0;
        do {
            unsigned char* const record =
                FindRecord(reader, Read<unsigned short>(&reinterpret_cast<TrackStreamerSectionPrefix*>(pending)->identifier, 0));
            if (record == nullptr) {
                std::abort();
            }
            CopyRecord(record, pending);

            Write<int>(reader, 0x1c, Read<int>(reader, 0x1c) + 1);
            ::nfs::world::ActivateTrackSection(static_cast<::nfs::world::TrackStreamer*>(self), reinterpret_cast<::nfs::world::TrackStreamerSectionPrefix*>(record));

            const int held = Read<int>(reader, offsetof(TrackStreamer, field_2c0));
            if (static_cast<unsigned>(held) >= kTrackLiveCapacity ||
                static_cast<unsigned>(obj->field_6c4) > kTrackPendingCapacity) {
                std::abort();
            }
            Write<unsigned char*>(reader, 0x2c4 + held * 4, record);
            Write<int>(reader, offsetof(TrackStreamer, field_2c0), held + 1);

            ++index;
            pending += 0x5c;
        } while (index < Read<int>(reader, offsetof(TrackStreamer, field_6c4)));
    }

    Write<int>(reader, offsetof(TrackStreamer, field_6c4), 0);
    return 1;
}

// Validate the reference block, then fix its section pointers in place.
int LoadReferenceTable(TrackStreamer* self, unsigned char* reader,
                       unsigned char* payload, unsigned length) {
    auto* const obj = static_cast<TrackStreamer*>(self);
    // Validate all variable records before publishing or rewriting any.
    unsigned offset = 0;
    while (offset < length) {
        const unsigned remaining = length - offset;
        if (remaining < 0x14u) {
            return 0;
        }
        const int count = Read<signed char>(payload + offset, 0x13);
        if (count < 0) {
            return 0;
        }
        const unsigned recordBytes = 0x14u + static_cast<unsigned>(count) * 8u;
        if (recordBytes > remaining) {
            return 0;
        }
        offset += recordBytes;
    }
    obj->field_8 = payload;
    unsigned char* const end = payload + length;
    obj->field_c = end;

    unsigned char* record = payload;
    while (record < end) {
        if (Read<signed char>(record, offsetof(TrackStreamerBundlePrefix, count)) > 0) {
            unsigned char* entry = record + 0x14;
            int taken = 0;
            do {
                Write<unsigned char*>(
                    entry, offsetof(TrackStreamerBundleEntry, section),
                    FindRecord(reader, Read<unsigned short>(entry, offsetof(TrackStreamerBundleEntry, key))));
                ++taken;
                entry += 8;
            } while (taken < Read<signed char>(record, offsetof(TrackStreamerBundlePrefix, count)));
        }
        record += Read<signed char>(record, offsetof(TrackStreamerBundlePrefix, count)) * 8 + 0x14;
    }
    return 1;
}
}  // namespace

// 0x0072BD60. Takes one chunk of the stream and files it away. thiscall with a
// single stack argument (`ret 0x4`); the answer is 1 for the four kinds it
// knows and 0 for anything else, and the caller at 0x0072D9A0 reads it.
//
// A chunk is a header of eight bytes -- kind at +0, byte length of the payload
// at +4 -- followed by the payload itself, so `chunk + 8` is what every branch
// stores. The reader keeps:
//
//   +0x000  the record table          +0x2C0  how many entries the list holds
//   +0x004  how many records it holds +0x2C4  the list itself, one word each
//   +0x008  the reference block       +0x6C4  how many pending records
//   +0x00C  its end                   +0x6C8  the pending records themselves
//   +0x010  the block of kind 0x34111
//   +0x014  how many 16-byte units the block of kind 0x34112 holds
//   +0x018  that block
//   +0x01C  a running count of records taken in
//
// 0x34110 is the record table itself. The payload length divided by 0x5C is the
// record count -- the original divides by the reciprocal 0xB21642C9 with a
// `shr edx,6` after it, which is exactly unsigned division by 92 for every
// 32-bit numerator. Then every record already pending at +0x6C8 is copied over
// the table record with the same key, counted, announced to 0x00727DE0, and
// appended to the list at +0x2C4; the pending count is cleared at the end.
//
// Validate the entire pending run and its keys before publishing a new table.
// A malformed or full run rejects the chunk without transferring ownership.
// Activation still precedes each append; an unexpected callback violation of
// the reserved queue room terminates instead of writing outside the array.
//
// 0x34113 is the reference block: a run of variable-length records, each with a
// signed byte count at +0x13 and that many eight-byte entries from +0x14. The
// 16-bit key at the head of each entry is resolved against the record table and
// the record address written back into the entry at +4 -- null when the key is
// unknown, which here is the ordinary answer and not a fault. The record length
// is re-read from the stream after the entries have been walked, exactly as the
// original does, and the walk ends at the block end kept at +0xC.
//
// 0x34111 and 0x34112 only remember where their payload starts; 0x34112 also
// remembers its length in units of sixteen bytes.
int NFS_THISCALL TrackStreamer::LoadChunk(TrackStreamer* self, const void* chunk) {
    auto* const obj = static_cast<TrackStreamer*>(self);
    unsigned char* const reader = static_cast<unsigned char*>(static_cast<void*>(self));
    unsigned char* const payload =
        const_cast<unsigned char*>(static_cast<const unsigned char*>(chunk)) + 8;
    const unsigned length = Read<unsigned>(chunk, 4);

    switch (Read<unsigned>(chunk, 0)) {
        case 0x34110u: {
            return LoadSectionTable(self, reader, payload, length);
        }

        case 0x34113u: {
            return LoadReferenceTable(self, reader, payload, length);
        }

        case 0x34111u:
            obj->field_10 = payload;
            return 1;

        case 0x34112u:
            obj->field_18 = payload;
            obj->field_14 = static_cast<int>(length >> 4);
            return 1;

        default:
            return 0;
    }
}

// 0x0072BF00, 114 bytes. Chunk handler: 0x00034110 unloads everything
// (0x00728730) and clears +0x00/+0x04; 0x00034113 clears +0x08/+0x0C;
// 0x00034111 clears +0x10; 0x00034112 clears +0x14/+0x18. Answers 1 for
// those four, else 0. thiscall, `ret 0x4`.
int NFS_THISCALL TrackStreamer::UnloadChunk(TrackStreamer* self, const unsigned* chunk) {
    auto* const trackstreamer = static_cast<::nfs::world::TrackStreamer*>(self);
    const unsigned tag = chunk[0];
    if (tag == 0x34110u) {
        ShutdownTrackStreaming(static_cast<TrackStreamer*>(self));
        trackstreamer->field_0 = nullptr;
        trackstreamer->field_4 = 0;
        return 1;
    }
    if (tag == 0x34113u) {
        trackstreamer->field_8 = nullptr;
        trackstreamer->field_c = nullptr;
        return 1;
    }
    if (tag == 0x34111u) {
        trackstreamer->field_10 = nullptr;
        return 1;
    }
    if (tag == 0x34112u) {
        trackstreamer->field_18 = nullptr;
        trackstreamer->field_14 = 0;
        return 1;
    }
    return 0;
}

int TrackStreamer::LoadRegisteredChunk(void* chunk) {
    return LoadChunk(&::nfs::world::TrackStreamer::Current(), chunk);
}

int TrackStreamer::UnloadRegisteredChunk(void* chunk) {
    return UnloadChunk(&::nfs::world::TrackStreamer::Current(),
                       static_cast<const unsigned*>(chunk));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0072bd60, nfs::world::TrackStreamer::LoadChunk);
NFS_DIAGNOSTIC_CODE(0x0072bd60, nfs::world::TrackStreamer::LoadChunk);
NFS_BIND_CODE(0x0072bf00, nfs::world::TrackStreamer::UnloadChunk);
NFS_DIAGNOSTIC_CODE(0x0072bf00, nfs::world::TrackStreamer::UnloadChunk);
