#include "game/world/streaming/seeulator_gate.h"
#include "game/world/streaming/track_streamer_zone_transition.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/streaming/track_streaming_zones.h"
#include "game/world/scenery/visible_section_directory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// A forty-fifth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x00731870, called once, from 0x00731B10.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0072CA00, `ret 0x4` -- thiscall on the registry object that lives at the
// fixed address 0x009A3B50, one stack argument.  Answers a record or null.

// 0x00723E40, bare `ret`, cdecl, four stack arguments, answer in eax: the new
// count.  Takes the list, how much of it is filled, how much it holds, and the
// object 0x009A3A4C points at.
using FilterFn = int(short* list, int count, int capacity, void* filter);

// 0x0072DF20, `ret 0x4` -- thiscall on the object at 0x009AA9D0, one stack
// argument, answer in al.  It writes exactly two `WORD`s through that pointer,
// one per turn of its two-turn loop, and reads nothing back, so what the
// buffer held on the way in does not matter.

// 0x00730460, `ret 0x4` -- thiscall on the same object, one stack argument.
// Reads exactly two `WORD`s back out of that pointer, `movsx` each and walks
// them against per-slot records at device+0xDE with a stride of 0x64.

}  // namespace

// 0x00731870, stdcall, `ret 0xC` -- the callee pops its own three stack
// arguments, so this is stdcall and not cdecl; the body reads neither ecx nor
// edx before writing them, so nothing else arrives in a register.
//
// Fills `list` with up to `capacity` sixteen-bit identifiers and answers how
// many it wrote.  Which identifiers depends on what the session at
// `session+0x80` is doing.
//
// The session's mode is `*(int*)(*(void**)(session+0x80) + 4)`.  Modes 15 and
// 16 take their key from the table of 0x70-byte records at 0x00919620 --
// record `mode - 14`, first dword, plus 0x40; every other mode takes it from
// `*(void**)(holder+0x40) + 0x40`.  Either way the key goes to the registry at
// 0x009A3B50 and comes back as a record or as null.
//
// On null the answer is the list at 0x009AA478, walked as a circular list
// through its own address as the sentinel: every node whose `+0xC` is
// congruent to less than ten modulo a hundred is written out.  The remainder
// is signed -- the original divides with `idiv` -- so a negative `+0xC` gives
// a negative remainder and passes the test, which is what `value % 100 < 10`
// means in C++ as well.
//
// On a record the answer is built in two passes.  The first walks identifiers
// 0x0A28 through 0x0A8B against the pointer table at 0x009A3BB0 and keeps
// every one whose entry exists and whose `+4` is non-zero; MSVC unrolled that
// by five, which is why the disassembly repeats the same test five times per
// turn with the fifth advancing the identifier by five.  The second walks the
// record's own list -- a signed sixteen-bit count at +0x10 and that many
// sixteen-bit entries from +0x12 -- and keeps the ones that pass the same
// test.  Negative entries are skipped before the table is indexed.
//
// Every write is guarded by `count < capacity` individually, so a full list
// stops the writing but not the walking.
//
// The tail runs only for mode 1.  It remembers the record's `+0xC` in
// 0x0090214C, hands the list to the filter at 0x00723E40 on every other frame
// -- `(*(int*)0x008F82F4 / 5) & 1`, a signed division the original does with
// the 0x66666667 reciprocal -- and finally polls the device at 0x009AA9D0 and
// commits what it answers.
//
// The two-word buffer that poll and commit share sits, in the original, on
// top of the first argument's stack slot: `lea eax,[esp+0x14]` at 0x00731ADA
// reaches the slot that held `list`.  That is not a mistake and not a pointer
// to `list` -- `list` is dead by then, its last read is at 0x00731A92, and
// MSVC put the local there because the slot was free.  Here it is a plain
// local, which is what it is.
//
// The two indexed tables are laundered through asm barriers so that GCC cannot
// fold `base + index * stride` into literals -- see rule 9 of the brief.
int NFS_STDCALL GrandSceneryCullInfo_WhatSectionsShouldWeDraw(short* list, int capacity,
                                           void* session) {
    void* const holder = At<void*>(session, 0x80u);
    const int mode = At<int>(holder, 0x4u);

    void* key;
    if (mode == 0xf || mode == 0x10) {
        unsigned char* records = reinterpret_cast<unsigned char*>(NFS_AT(bss_00919620));
        asm("" : "+r"(records));
        void* const record = *reinterpret_cast<void**>(
            records + static_cast<unsigned>(mode - 14) * 0x70u);
        key = static_cast<unsigned char*>(record) + 0x40u;
    } else {
        key = static_cast<unsigned char*>(At<void*>(holder, 0x40u)) + 0x40u;
    }

    void* const found = ::nfs::world::FindVisibleSectionRegion(
        &::nfs::world::VisibleSectionManager::Shared(), static_cast<const float*>(key));

    int count = 0;

    if (found == nullptr) {
        void* node = NFS_OBJ(bss_009AA478, .field_00);
        while (node != reinterpret_cast<void*>(NFS_AT(bss_009AA478))) {
            const int value = At<int>(node, 0xcu);
            if (value % 100 < 10 && count < capacity) {
                list[count] = static_cast<short>(value);
                ++count;
            }
            node = At<void*>(node, 0x0u);
        }
    } else {
        unsigned char* table = reinterpret_cast<unsigned char*>(::nfs::world::VisibleSectionManager::Shared().SectionSlotAddress());
        asm("" : "+r"(table));

        for (int base = 0xa28; base < 0xa8c; base += 5) {
            for (int step = 0; step < 5; ++step) {
                const int identifier = base + step;
                void* const entry = *reinterpret_cast<void**>(
                    table + static_cast<unsigned>(identifier) * 4u);
                if (entry == nullptr || At<int>(entry, 0x4u) == 0) {
                    continue;
                }
                if (count >= capacity) {
                    continue;
                }
                list[count] = static_cast<short>(identifier);
                ++count;
            }
        }

        for (int index = 0; index < At<short>(found, 0x10u); ++index) {
            const int identifier =
                At<short>(found, 0x12u + static_cast<unsigned>(index) * 2u);
            if (identifier < 0) {
                continue;
            }
            void* const entry = *reinterpret_cast<void**>(
                table + static_cast<unsigned>(identifier) * 4u);
            if (entry == nullptr || At<int>(entry, 0x4u) == 0) {
                continue;
            }
            if (count >= capacity) {
                continue;
            }
            list[count] = static_cast<short>(identifier);
            ++count;
        }
    }

    if (At<int>(At<void*>(session, 0x80u), 0x4u) != 1) {
        return count;
    }

    int marker = -1;
    if (found != nullptr) {
        marker = At<short>(found, 0xcu);
    }
    if (marker != Global<int>(NFS_AT(data_0090214C))) {
        Global<int>(NFS_AT(data_0090214C)) = marker;
        if (Global<int>(NFS_AT(seeulatorEnabledWord)) == 0) {
            return count;
        }
    }

    if (Global<int>(NFS_AT(seeulatorEnabledWord)) == 0) {
        return count;
    }

    void* const filter = Global<void*>(NFS_AT(bss_009A3A4C));
    if (filter != nullptr &&
        ((NFS_OBJ(realTimeTicks) / 5) & 1) != 0) {
        count = ::nfs::CodeAt<FilterFn>(0x00723e40u)(list, count, capacity,
                                                     filter);
    }

    if (Global<int>(NFS_AT(seeulatorEnabledWord)) == 0) {
        return count;
    }
    if (Global<int>(NFS_AT(bss_009A3A54)) == 0) {
        return count;
    }

    const unsigned char busy = Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1));
    Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b0)) = 1;
    Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_e4)) = 0xffffffffu;
    Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_148)) = 0xffffffffu;

    if (busy == 0 && Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_838)) != 0u) {
        short pair[2];
        void* const device = &::nfs::world::TrackStreamer::Current();
        if (DetermineTrackStreamingZones(static_cast<TrackStreamer*>(device), pair)) {
            SwitchTrackStreamingZones(static_cast<TrackStreamer*>(device), pair);
        }
    }

    Global<int>(NFS_AT(bss_009A3A54)) = 0;
    return count;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00731870, nfs::world::GrandSceneryCullInfo_WhatSectionsShouldWeDraw);
NFS_DIAGNOSTIC_CODE(0x00731870, nfs::world::GrandSceneryCullInfo_WhatSectionsShouldWeDraw);
