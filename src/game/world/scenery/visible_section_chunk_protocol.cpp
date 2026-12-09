#include "game/world/scenery/visible_zone_marker.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/streaming/track_streamer_zone_transition.h"
#include "game/world/streaming/track_streaming_zones.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
template<class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}
template<class T> const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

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

// The caller supplies the outer header and its declared payload. Validate
// that payload before intrusive links or globals are written; this does not
// establish the size of the caller's underlying allocation.
bool HasValidWorldRecords(const unsigned char* payload, unsigned remaining) {
    while (remaining != 0u) {
        if (remaining < 8u) {
            return false;
        }
        const unsigned id = Read<unsigned>(payload, 0);
        const unsigned bytes = Read<unsigned>(payload, 4);
        remaining -= 8u;
        if (bytes > remaining) {
            return false;
        }
        const unsigned char* record = payload + 8;
        if (id == 0x34152u || id == 0x34153u) {
            const unsigned prefix = id == 0x34152u ? 0x24u : 0x14u;
            const unsigned stride = id == 0x34152u ? 8u : 2u;
            const int count_offset = id == 0x34152u ? 0xAu : 0xFu;
            unsigned record_bytes = bytes;
            while (record_bytes != 0u) {
                if (record_bytes < prefix) {
                    return false;
                }
                const int count = Read<signed char>(record, count_offset);
                if (count < 0) {
                    return false;
                }
                const unsigned extra = static_cast<unsigned>(count) * stride;
                if (extra > record_bytes - prefix) {
                    return false;
                }
                const unsigned size = prefix + extra;
                record += size;
                record_bytes -= size;
            }
        } else if (id == 0x34151u && bytes < sizeof(unsigned)) {
            return false;
        }
        // 0x34155 consumes floor(bytes / 0x4C) full records, leaving any
        // trailing bytes untouched. Unknown IDs are skipped in the same way.
        payload += 8u + bytes;
        remaining -= bytes;
    }
    return true;
}

// Every ring in this function is circular and intrusive: the head is two words,
// next at +0 and previous at +4, and a node has the same two words at its own
// head. Appending is the four stores the original writes out at each of its
// five sites, and always in this order.
inline void AppendToRing(unsigned char* head, unsigned char* node) {
    unsigned char* const last = Read<unsigned char*>(head, 4);
    Write<unsigned char*>(last, 0, node);
    Write<unsigned char*>(head, 4, node);
    Write<unsigned char*>(node, 4, last);
    Write<unsigned char*>(node, 0, head);
}

// Walks a ring looking for the first node whose sixteen-bit field at `offset`
// equals `wanted`; the head itself is never a candidate and the answer for a
// ring that has none is null.
inline unsigned char* FindInRing(unsigned char* head, int offset,
                                 unsigned short wanted) {
    unsigned char* node = Read<unsigned char*>(head, 0);
    while (node != head) {
        if (Read<unsigned short>(node, offset) == wanted) {
            return node;
        }
        node = Read<unsigned char*>(node, 0);
    }
    return nullptr;
}

// Each role consumes the already validated, held record span.
void LoadBoundaryRecords(VisibleSectionManager* manager, unsigned char* part,
                         unsigned char* part_end) {
    unsigned char* record = part + 8;
    while (record < part_end) {
        const int value = Read<short>(record, 8);
        const int quotient = value / 100;
        const int remainder = value % 100;
        const signed char letter =
            static_cast<signed char>(quotient + 0x40);

        unsigned bound_at = NFS_AT(data_00903164);
        __asm__("" : "+r"(bound_at));
        int bound;
        __builtin_memcpy(&bound,
                         reinterpret_cast<const void*>(bound_at),
                         sizeof bound);

        if (letter >= 0x41 && letter <= 0x54 && remainder >= 1 &&
            remainder < bound) {
            AppendToRing(
                reinterpret_cast<unsigned char*>(&manager->field_0), record);
        } else {
            AppendToRing(
                reinterpret_cast<unsigned char*>(&manager->field_8), record);
        }

        record += Read<signed char>(record, 0xa) * 8 + 0x24;
    }
}

void ResolveRegionRecords(VisibleSectionManager* manager, unsigned char* part,
                          unsigned char* part_end) {
    unsigned char* record = part + 8;
    while (record < part_end) {
        AppendToRing(
            reinterpret_cast<unsigned char*>(&manager->field_10), record);

        const unsigned short wanted = Read<unsigned short>(record, 0xc);
        unsigned char* found = FindInRing(reinterpret_cast<unsigned char*>(&manager->field_0),
                                       8, wanted);
        if (found == nullptr) {
            found = FindInRing(reinterpret_cast<unsigned char*>(&manager->field_8),
                               8, wanted);
        }
        Write<unsigned char*>(record, 8, found);

        record += Read<signed char>(record, 0xf) * 2 + 0x14;
    }

    unsigned char* const named = FindInRing(reinterpret_cast<unsigned char*>(&manager->field_10),
                                            0xc, 0x199);
    Write<unsigned char*>(reinterpret_cast<void*>(NFS_AT(bss_009A3A80)), 0,
                          named);
    unsigned char* const other = FindInRing(reinterpret_cast<unsigned char*>(&manager->field_10),
                                            0xc, 0x13a);
    Write<unsigned char*>(reinterpret_cast<void*>(NFS_AT(bss_009A3A84)), 0,
                          other);
}

}  // namespace

// 0x00731E70: load an eight-byte {id, payloadBytes} chunk header.
// Container 0x80034150 carries validated boundary/region runs, a bounds word
// and fixed-size records; 0x34158 contributes one intrusive ring node.
// The final zone switch borrows one four-byte public-frame slot across both calls.
int NFS_THISCALL VisibleSectionManager::LoadChunk(VisibleSectionManager* manager, const void* chunk) {
    unsigned char* const block =
        const_cast<unsigned char*>(static_cast<const unsigned char*>(chunk));

    const unsigned id = Read<unsigned>(block, 0);

    if (id != 0x80034150u) {
        if (id == 0x34158u) {
            // The intrusive node needs both 32-bit links in its payload.
            // The original 0x007320B0/0x007320B3 writes them without a bound.
            if (Read<unsigned>(block, 4) < 8u) {
                return 0;
            }
            AppendToRing(reinterpret_cast<unsigned char*>(&manager->field_48), block + 8);
            return 1;
        }
        return 0;
    }

    const unsigned payload_bytes = Read<unsigned>(block, 4);
    if (!HasValidWorldRecords(block + 8, payload_bytes)) {
        return 0;
    }
    unsigned char* const end = block + 8 + payload_bytes;
    unsigned char* part = block + 8;

    while (part < end) {
        const unsigned part_id = Read<unsigned>(part, 0);
        unsigned char* const part_end = part + 8 + Read<unsigned>(part, 4);

        if (part_id == 0x34152u) {
            LoadBoundaryRecords(manager, part, part_end);
        } else if (part_id == 0x34153u) {
            ResolveRegionRecords(manager, part, part_end);
        } else if (part_id == 0x34151u) {
            unsigned char* const word = part + 8;
            manager->field_54 = word;
            const unsigned bound = Read<unsigned>(word, 0);
            Write<unsigned>(reinterpret_cast<void*>(NFS_AT(data_00903164)), 0, bound);
        } else if (part_id == 0x34155u) {
            const int count =
                static_cast<int>(Read<unsigned>(part, 4) / 0x4cu);
            unsigned char* record = part + 8;
            for (int index = 0; index < count; ++index) {
                AppendToRing(reinterpret_cast<unsigned char*>(&manager->field_20), record);
                record += 0x4c;
            }
        }
        // 0x00034154 is known and does nothing; anything else is skipped.

        part = part + 8 + Read<unsigned>(part, 4);
    }

    VisibleZoneMarker::Initialize();

    const unsigned none = 0xffffffffu;
    Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_e4)) = none;
    Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_148)) = none;

    const unsigned char busy = Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1));
    Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b0)) = 1u;

    if (busy == 0) {
        const unsigned ready = Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_838));
        if (ready != 0) {
            unsigned slot = 0;
            if (DetermineTrackStreamingZones(&::nfs::world::TrackStreamer::Current(), reinterpret_cast<short*>(&slot)) !=
                0) {
                SwitchTrackStreamingZones(
                    &::nfs::world::TrackStreamer::Current(),
                    reinterpret_cast<const short*>(&slot));
            }
        }
    }

    return 1;
}

// 0x00729A80: initialize the container rings, or unlink a declared pair.
int NFS_THISCALL VisibleSectionManager::HandleChunkMessage(VisibleSectionManager* manager, const void* message) {
    void* const self = manager;
    const unsigned code = At<unsigned>(message, 0x0);
    if (code == 0x80034150u) {
        manager->field_0 = self;
        manager->field_4 = self;
        void* ring = static_cast<char*>(self) + 0x8;
        At<void*>(ring, 0x0) = ring;
        At<void*>(ring, 0x4) = ring;
        ring = static_cast<char*>(self) + 0x20;
        At<void*>(ring, 0x0) = ring;
        At<void*>(ring, 0x4) = ring;
        ring = static_cast<char*>(self) + 0x10;
        At<void*>(ring, 0x0) = ring;
        At<void*>(ring, 0x4) = ring;
        manager->field_54 = 0u;
        return 1;
    }
    if (code == 0x34158u) {
        // A malformed chunk has no complete intrusive link pair to unlink.
        if (At<unsigned>(message, 0x4) < 8u) {
            return 0;
        }
        void* const previous = At<void*>(message, 0x8);
        void* const following = At<void*>(message, 0xc);
        At<void*>(following, 0x0) = previous;
        At<void*>(previous, 0x4) = following;
        return 1;
    }
    return 0;
}

int VisibleSectionManager::LoadRegisteredChunk(void* chunk) {
    return LoadChunk(&::nfs::world::VisibleSectionManager::Shared(), chunk);
}

int VisibleSectionManager::UnloadRegisteredChunk(void* chunk) {
    return HandleChunkMessage(&::nfs::world::VisibleSectionManager::Shared(), chunk);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00731e70, nfs::world::VisibleSectionManager::LoadChunk);
NFS_DIAGNOSTIC_CODE(0x00731e70, nfs::world::VisibleSectionManager::LoadChunk);
NFS_BIND_CODE(0x00729a80, nfs::world::VisibleSectionManager::HandleChunkMessage);
NFS_DIAGNOSTIC_CODE(0x00729a80, nfs::world::VisibleSectionManager::HandleChunkMessage);
