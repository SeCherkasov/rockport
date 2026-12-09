#include "core/hook.h"
#include "core/original.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/world/original_data/objects.h"

// 0x00727480, 485 bytes. thiscall with three stack arguments and `ret 0xc`.
// The answer is a record pointer or null.
//
// It is the step of an iteration, not a one-shot query: the caller starts with
// a null cursor and feeds back whatever came out until it gets null. Both of
// our callers are written that way -- lua/equalrunbinary.cpp at 0x00621720
// and audio/momentleaves.cpp at 0x004B5620.
//
// The object carries a row of cells of 0x4C bytes each, the first at +0x0C,
// and the second argument picks one. A cell is
//
//     +0x04  first record
//     +0x08  one past the last record
//     +0x0C  two floats, the low corner of the cached query box
//     +0x14  two floats, its high corner
//     +0x1C  how many records the box caught last time it was rebuilt
//     +0x20  how many queries were answered off the cache
//     +0x24  how many times the box was rebuilt
//     +0x28  how many queries fell through to the whole row
//     +0x2C  eight record pointers -- the cache itself
//
// and 0x2C plus eight words is exactly the 0x4C the stride says. The object
// also keeps, at +0x480, the largest count any cell has ever cached.
//
// A record is walked by the signed halfword at +0x42, which is its own length
// in bytes, so the row is a run of variable-sized records rather than an array.
// What is read out of one:
//
//     +0x19  the byte this function writes: the record's index in the cache
//     +0x20  two floats, the record's own low corner
//     +0x28  two floats, its high corner
//     +0x40  a signed halfword, the number of corners of its outline
//     +0x44  the outline itself, pairs of floats
//
// Three shapes, and which one runs is decided before any of them:
//
//   * the query point is null. Nothing is cached and nothing is tested: the
//     walk answers the next record there is;
//   * the point still falls inside the cached box, grown by nothing
//     (0x0045F9F0 with a zero margin). The cache stands;
//   * it does not. The box is rebuilt around the point with the margin at
//     0x008B2A04 on each side, the whole row is swept, and every record whose
//     own box overlaps the new one is counted. The first eight are also
//     remembered, and each of those is told its own index.
//
// After either of the last two the cache is usable only if the count came out
// at eight or below -- more than eight and the eight slots hold a prefix, not
// the answer -- and that one bit is what sends the walk to the cache or to the
// whole row. It is also why the count is kept past eight: it is the high-water
// mark at +0x480, not an index.
//
// The cursor is resumed differently on the two walks, and that is the point of
// the byte at +0x19. Walking the row, the next record is the cursor plus its
// own length. Walking the cache, it is the slot after the one the cursor was
// remembered in.
//
// Both walks ask the same two questions of a record, in the same order: does
// the point fall in the record's own box (0x0045F9F0 again, margin zero), and
// if so, does it fall inside the outline (0x004601B0). The second is the
// expensive one and the first exists to keep it away.
//
// The writes into the box are kept in the original's order -- low x, low y,
// high x, high y, with the point re-read for each -- because the caller is
// free to hand in a point that lives in the cell itself.
//
// Subsystem: left in the debt. Of the fourteen callers only two are ours, and
// they answer differently (audio and the debt); the three helpers are all
// math, which says what the body computes and not what owns it.

namespace nfs::math {
// math/vecmid.cpp
int PointInsideGrownRange(const float* low, const float* high,
                          const float* point, float margin);
int RangesOverlap(const float* low, const float* high, const float* otherLow,
                  const float* otherHigh);
// math/geom34.cpp
bool PointInsideRingOnStack(const void* point, const void* ring, int count);
}  // namespace nfs::math

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The two questions asked of one record, in the original's order.
bool RecordHolds(unsigned char* record, const float* point) {
    if (::nfs::math::PointInsideGrownRange(&At<float>(record, 0x20u),
                                           &At<float>(record, 0x28u), point,
                                           0.0f) == 0) {
        return false;
    }
    return ::nfs::math::PointInsideRingOnStack(point, record + 0x44,
                                               At<short>(record, 0x40u));
}

}  // namespace

void* NFS_THISCALL TrackPathManager_FindZone(void* self, const float* point,
                                            int kind, void* cursor) {
    auto* const trackPathManager = static_cast<::nfs::world::TrackPathManager*>(self);
    unsigned char* const cell =
        static_cast<unsigned char*>(self) + 0xcu + kind * 0x4c;

    bool cached = false;

    if (point != nullptr) {
        float* const low = &At<float>(cell, 0x0cu);
        float* const high = &At<float>(cell, 0x14u);

        if (::nfs::math::PointInsideGrownRange(low, high, point, 0.0f) != 0) {
            cached = At<int>(cell, 0x1cu) <= 8;
        } else {
            const float margin = Constant(NFS_AT(rdata_008B2A04));
            unsigned char* const end = At<unsigned char*>(cell, 0x08u);
            unsigned char* record = At<unsigned char*>(cell, 0x04u);

            low[0] = point[0] - margin;
            low[1] = point[1] - margin;
            high[0] = point[0] + margin;
            high[1] = point[1] + margin;

            At<int>(cell, 0x1cu) = 0;
            At<int>(cell, 0x24u) += 1;

            while (record < end) {
                if (::nfs::math::RangesOverlap(low, high,
                                               &At<float>(record, 0x20u),
                                               &At<float>(record, 0x28u)) !=
                    0) {
                    const int held = At<int>(cell, 0x1cu);
                    if (held < 8) {
                        At<unsigned char>(record, 0x19u) =
                            static_cast<unsigned char>(held);
                        At<unsigned char*>(
                            cell, 0x2cu + static_cast<unsigned>(
                                              At<int>(cell, 0x1cu)) * 4u) =
                            record;
                    }
                    At<int>(cell, 0x1cu) += 1;
                }
                record += At<short>(record, 0x42u);
            }

            const int held = At<int>(cell, 0x1cu);
            cached = held <= 8;
            const int mark = trackPathManager->field_480;
            trackPathManager->field_480 = mark > held ? mark : held;
        }
    }

    if (!cached) {
        At<int>(cell, 0x28u) += 1;

        unsigned char* record = At<unsigned char*>(cell, 0x04u);
        unsigned char* const end = At<unsigned char*>(cell, 0x08u);
        if (cursor != nullptr) {
            record = static_cast<unsigned char*>(cursor) +
                     At<short>(cursor, 0x42u);
        }

        while (record < end) {
            // A null point asks for the next record and nothing else. The
            // original tests it inside the loop, where it can never change;
            // the answer is the same either way.
            if (point == nullptr) {
                return record;
            }
            if (RecordHolds(record, point)) {
                return record;
            }
            record += At<short>(record, 0x42u);
        }
        return nullptr;
    }

    At<int>(cell, 0x20u) += 1;

    int index = 0;
    if (cursor != nullptr) {
        index = At<signed char>(cursor, 0x19u) + 1;
    }
    if (index >= At<int>(cell, 0x1cu)) {
        return nullptr;
    }

    do {
        unsigned char* const record =
            At<unsigned char*>(cell, 0x2cu + static_cast<unsigned>(index) * 4u);
        if (RecordHolds(record, point)) {
            return record;
        }
        ++index;
    } while (index < At<int>(cell, 0x1cu));

    return nullptr;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00727480, nfs::world::TrackPathManager_FindZone);
NFS_DIAGNOSTIC_CODE(0x00727480, nfs::world::TrackPathManager_FindZone);
