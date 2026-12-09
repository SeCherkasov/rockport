#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamerqueuesafety.h"

#include "core/hook.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
int Get2PlayerSectionNumber(int code, const char* platform);

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Publish one section claim and account its pending load for this slot.
void ClaimCurrentSection(TrackStreamer* self, unsigned char* record, unsigned slot) {
    At<unsigned>(record, 0x38) = Global<unsigned>(NFS_AT(realTimeTicks));

    const unsigned char flags = At<unsigned char>(record, 0xb);
    if (flags == 0u) {
        const int live = At<int>(self, 0x2c0);
        if (static_cast<unsigned>(live) >= kTrackLiveCapacity) {
            // Leave this section unclaimed so a later zone refresh can retry.
            return;
        }
        At<void*>(self, 0x2c4u + static_cast<unsigned>(live) * 4u) = record;
        ++At<int>(self, 0x2c0);
    }

    const int wide = static_cast<int>(static_cast<signed char>(flags));
    if ((wide & static_cast<int>(1u << slot)) != 0) {
        return;
    }

    At<unsigned char>(record, 0xb) =
        static_cast<unsigned char>(static_cast<unsigned char>(1u << slot) |
                                   flags);
    if (At<int>(record, 0xc) > 2) {
        return;
    }

    unsigned char* const bucket =
        &At<unsigned char>(self, slot * 0x64u + 0xc0u);
    ++At<int>(bucket, 0x34);
    At<int>(bucket, 0x3c) += At<int>(record, 0x18);
}
}  // namespace

// 0x00728060. thiscall, `ret 0xC`.
//
// A list of region numbers is marked. Each number sets its bit in the bitmap
// whose base is at +0x84C; when the flag at +0xB0 is up the number is first
// put through the platform translation at 0x007242A0 and the translated one is
// written back into the caller's array. The region table is then searched for
// a record carrying that number, and the record is stamped, appended to the
// live array if no one has claimed it yet, and given the caller's slot bit.
//
// Two widths matter here and they are not the same. The bit is tested against
// the flag byte widened with `movsx` and a 32-bit `1 << slot`, so a slot above
// seven tests a bit that is not in the byte at all; it is then set with an
// 8-bit `shl`, which for the same slot would shift the bit out and store the
// old flags back. Slots in use are 0 to 2 and neither case arises, but the two
// shifts stand apart here because they stand apart there.
void NFS_THISCALL TrackStreamer::AddCurrentSections(TrackStreamer* self, short* numbers, int count,
                                                   unsigned slot) {
    auto* const trackStreamer = static_cast<::nfs::world::TrackStreamer*>(self);
    for (int i = 0; i < count; ++i) {
        const int number = numbers[i];
        unsigned char* const bitmap =
            static_cast<unsigned char*>(trackStreamer->field_84c);
        bitmap[number >> 3] |= static_cast<unsigned char>(1u << (number & 7));

        if (trackStreamer->field_b0 != 0u) {
            numbers[i] = static_cast<short>(nfs::world::Get2PlayerSectionNumber(
                numbers[i], reinterpret_cast<const char*>(NFS_AT(rdata_008A87A4))));
        }

        const short wanted = numbers[i];
        unsigned char* record = At<unsigned char*>(self, 0x0);
        bool found = false;
        if (At<int>(self, 0x4) > 0) {
            int index = 0;
            for (;;) {
                if (At<short>(record, 0x8) == wanted) {
                    found = true;
                    break;
                }
                ++index;
                record += 0x5c;
                if (index >= At<int>(self, 0x4)) {
                    break;
                }
            }
        }
        if (!found) {
            continue;
        }

        ClaimCurrentSection(self, record, slot);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00728060, nfs::world::TrackStreamer::AddCurrentSections);
NFS_DIAGNOSTIC_CODE(0x00728060, nfs::world::TrackStreamer::AddCurrentSections);
