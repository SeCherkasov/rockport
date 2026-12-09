#include "game/world/streaming/seeulator_gate.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/world/streaming/track_streamer_live_regions.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


// The word copy MSVC inlined at 0x0072DEBB as `rep movsd` for the whole
// dwords plus `rep movsw` for the odd word left over. One `rep movsw` moves
// the same bytes in the same order; the split only saved the original a few
// cycles. A loop here would become a call to memcpy at -O3 and the original makes
// no call there.
inline void CopyShorts(void* destination, const void* source, unsigned count) {
    __asm__ volatile("rep movsw"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory", "cc");
}


// Build both fixed-heading submissions in the caller-owned WORD scratch.
int BuildDefaultIdentifiers(TrackStreamer* self, unsigned short* buffer) {
    buffer[0] = 0x09c4;
    buffer[1] = 0x0960;
    buffer[2] = 0x0a28;
    int length = 3;

    if (*reinterpret_cast<int*>(NFS_AT(seeulatorEnabledWord)) != 0 &&
        *reinterpret_cast<int*>(NFS_AT(bss_009A3A4C)) != 0) {
        buffer[3] = static_cast<unsigned short>(*reinterpret_cast<unsigned*>(
            NFS_AT(bss_009A3A4C)));
        length = 4;
    }

    for (unsigned offset = 0x850; offset <= 0x856; offset += 2) {
        const unsigned short extra = At<unsigned short>(self, offset);
        if (extra != 0) {
            buffer[length] = extra;
            ++length;
        }
    }

    return length;
}

// The first registry matches a held key; only its miss walks the directory
// against the record's current key. Both paths use the same public scratch.
bool ResolveZoneIdentifiers(unsigned char* record, short key,
                            unsigned short* buffer, int& written) {
    bool resolved = false;
    auto& sections = VisibleSectionManager::Shared();

    void* const firstSentinel = &sections.field_20;
    for (void* node = sections.field_20;
         node != firstSentinel; node = At<void*>(node, 0x0)) {
        const int held = At<short>(node, 0x18);
        if (held <= 0) {
            continue;
        }
        const short* const identifiers = &At<short>(node, 0x1a);
        int at = 0;
        while (at < held && identifiers[at] != key) {
            ++at;
        }
        if (at < held) {
            written = ::nfs::world::CollectVisibleSections(
                &sections, node, reinterpret_cast<short*>(buffer), 0x180);
            resolved = true;
            break;
        }
    }

    if (!resolved) {
        void* const secondSentinel = &sections.field_10;
        unsigned char* found = nullptr;
        void* entry = sections.field_10;
        if (entry != secondSentinel) {
            while (At<short>(entry, 0xc) != At<short>(record, 0x0)) {
                entry = At<void*>(entry, 0x0);
                if (entry == secondSentinel) {
                    break;
                }
            }
            if (entry != secondSentinel) {
                found = static_cast<unsigned char*>(entry);
            }
        }

        if (found == nullptr) {
            return false;
        }
        const int held = *reinterpret_cast<short*>(found + 0x10);
        if (held > 0x180) {
            return false;
        }
        if (held > 0) {
            CopyShorts(buffer, found + 0x12, static_cast<unsigned>(held));
            written = held;
        }
    }

    return true;
}
}  // namespace

// ---------------------------------------------------------------------------
// 0x0072DD70 -- hand three lists of sixteen-bit identifiers to 0x00728060.
//
// The first list is built here. It opens with 0x09C4, 0x0960 and 0x0A28, takes
// the word at 0x009A3A4C as a fourth when both it and 0x009A3A48 are set, and
// then takes whichever of the four words at +0x850..+0x856 of `this` are not
// zero. That list goes to 0x00728060 twice, once with a zero and once with a
// one -- the same identifiers under two headings.
//
// The other two lists are looked up rather than built, once for each of the
// two records at +0xDE and +0x142 (0x64 apart). The key is the signed word at
// the front of the record; a key that is not positive skips the record whole.
// The key is searched for first in the circular list whose sentinel is the
// address 0x009A3B70 -- each node of it holds a count at +0x18 and that many
// words from +0x1A -- and a node that holds the key hands the whole job to
// 0x0072C750, which fills the buffer itself and answers with how many words it
// wrote. Failing that, the key is looked for in the second circular list at
// 0x009A3B60, matching the word at +0x0C of a node, and the words at +0x12 of
// the node that matches are copied out, as many as the word at +0x10 says.
//
// A missing registry key or a list larger than the local 384-WORD buffer is
// rejected for that pass. Do not submit a truncated set of identifiers.
//
// `ret` with no operand and `this` in ecx: thiscall with no stack arguments.
void NFS_THISCALL TrackStreamer::SubmitRegionIdentifiers(TrackStreamer* self) {
    TrackStreamerLiveRegions(*static_cast<TrackStreamer*>(self)).DeactivateAll();

    unsigned short buffer[0x180];
    const int length = BuildDefaultIdentifiers(self, buffer);

    TrackStreamer::AddCurrentSections(self, reinterpret_cast<short*>(buffer), length, 0u);
    TrackStreamer::AddCurrentSections(self, reinterpret_cast<short*>(buffer), length, 1u);

    unsigned char* record = static_cast<unsigned char*>(static_cast<void*>(self)) + 0xde;
    for (int pass = 0; pass < 2; ++pass, record += 0x64) {
        const short key = At<short>(record, 0x0);
        if (key <= 0) {
            continue;
        }

        int written = 0;
        if (!ResolveZoneIdentifiers(record, key, buffer, written)) {
            continue;
        }

        if (static_cast<unsigned>(written) > 0x180u) {
            continue;
        }
        TrackStreamer::AddCurrentSections(self, reinterpret_cast<short*>(buffer), written,
                                         static_cast<unsigned>(pass));
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072dd70, nfs::world::TrackStreamer::SubmitRegionIdentifiers);
NFS_DIAGNOSTIC_CODE(0x0072dd70, nfs::world::TrackStreamer::SubmitRegionIdentifiers);
