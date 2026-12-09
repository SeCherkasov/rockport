#include "core/field.h"
#include "game/attrib/profiles/licensed_track_count.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/audio/music/music_request_storage.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
}  // namespace nfs::time



// AdvanceVoiceRequest, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The 24-byte record of the request table at 0x008F2080. Its fields, as the
// two loops below read them:
//   +0x00  the request word, its top four bits a state and the rest a mask
//   +0x04  the mask still to serve
//   +0x08  non-zero while the request is live
//   +0x0C  where the search for the next bit left off
//   +0x10  the bit being served, -1 for none
//   +0x14  non-zero when the choice is made by the picker rather than in order
unsigned char* Request(int index) {
    // The two initial stores precede the -1 test and can address the prefix.
    return reinterpret_cast<unsigned char*>(MusicRequestAddress(static_cast<unsigned>(index)));
}

}  // namespace

// 0x004F4CD0. The voice at +0x150 of the object gives up whatever it was
// serving and looks for the next thing to serve, and keeps looking until the
// request runs dry or the request table says stop.
//
// A request is 24 bytes at 0x008F2080, described beside `Request` above. The
// mask at +0x04 is refilled from the low twenty-eight bits of the request
// word each time it empties, and the four bits above that -- the state -- are
// what the refill drops.
//
// Two ways of picking the next bit stand side by side. When +0x14 of the
// request is zero the bits are taken in order: the table two hops off the
// global at 0x0091CF90 is indexed from where +0x0C left off, and the first of
// its entries whose bit is still set in the mask wins. When +0x14 is not
// zero the picker chooses instead: the set bits are counted, 0x004AECF0 is
// asked for one of them by ordinal, and the walk runs a second time to turn
// that ordinal back into a bit.
//
// The bound of both walks is the global count at 0x008F42C4, and the original
// reloads it inside the ordered walk on every turn because the same register
// carries the trial bit. That reload is kept: the register it shares is what
// makes the value it holds at the second walk depend on which way the first
// one left.
//
// The register that carries -1 through the body is likewise kept as a
// variable rather than folded into a constant. It starts at -1, is loaded
// with the mask before the ordered walk and put back to -1 when that walk
// runs out, and it is what the loop below compares the voice index against.
// Written as a constant the loop would be right in every case the game
// actually reaches and wrong in the one it does not.
void NFS_THISCALL AdvanceVoiceRequest_4f4cd0(void* self) {
    int sentinel = -1;

    At<int>(Request(At<int>(self, 0x150)), 0x10) = sentinel;
    At<unsigned>(Request(At<int>(self, 0x150)), 0x00) &= 0x0fffffffu;
    if (At<int>(self, 0x150) == sentinel) {
        return;
    }

    int ceiling = Global<int>(::nfs::attrib::LicensedTrackCountAddress());

    for (;;) {
        const int voice = At<int>(self, 0x150);
        unsigned char* const request = Request(voice);
        if (At<unsigned>(request, 0x00) == 0) {
            return;
        }
        if (voice == sentinel) {
            return;
        }

        unsigned char* const order =
            At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);

        if (At<unsigned>(request, 0x04) == 0 && At<int>(request, 0x08) != 0) {
            unsigned char* const again = Request(At<int>(self, 0x150));
            At<unsigned>(again, 0x04) =
                At<unsigned>(again, 0x00) & 0x0fffffffu;
            At<int>(Request(At<int>(self, 0x150)), 0x0c) = sentinel;
        }

        unsigned char* const slot = Request(At<int>(self, 0x150));

        if (At<int>(slot, 0x14) == 0) {
            // The ordered walk.
            int step = At<int>(slot, 0x0c) + 1;
            int bit = 0;
            bool found = false;
            if (step < ceiling) {
                sentinel = static_cast<int>(At<unsigned>(slot, 0x04));
                const unsigned char* entry = order + step * 8 + 0x324;
                do {
                    bit = At<int>(entry, 0);
                    const unsigned probe = 1u << (bit & 31);
                    if ((static_cast<unsigned>(sentinel) & probe) != 0) {
                        found = true;
                        break;
                    }
                    ceiling = Global<int>(::nfs::attrib::LicensedTrackCountAddress());
                    ++step;
                    entry += 8;
                } while (step < ceiling);
                if (!found) {
                    sentinel = -1;
                }
            }

            if (found) {
                At<int>(Request(At<int>(self, 0x150)), 0x10) = bit;
                At<unsigned>(Request(At<int>(self, 0x150)), 0x04) ^=
                    1u << (bit & 31);
                if (At<unsigned>(Request(At<int>(self, 0x150)), 0x04) != 0) {
                    return;
                }
                unsigned char* const refill = Request(At<int>(self, 0x150));
                At<unsigned>(refill, 0x04) =
                    At<unsigned>(refill, 0x00) & 0x0fffffffu;
                unsigned char* const last = Request(At<int>(self, 0x150));
                At<unsigned>(last, 0x04) ^= 1u << (step & 31);
                return;
            }

            if (At<int>(Request(At<int>(self, 0x150)), 0x08) == 0) {
                return;
            }
        } else {
            // The picked walk. The count first, then the choice, then the
            // same walk again to turn the ordinal back into a bit.
            int live = 0;
            if (ceiling > 0) {
                const unsigned mask =
                    At<unsigned>(Request(At<int>(self, 0x150)), 0x04);
                int index = 0;
                do {
                    if ((mask & (1u << (index & 31))) != 0) {
                        ++live;
                    }
                    ++index;
                } while (index < ceiling);
            }

            using NowFn = int();
            Global<int>(NFS_AT(bss_00911FE0)) = ::nfs::CodeAt<NowFn>(0x0045ce40u)();

            using PickFn = unsigned NFS_STDCALL(unsigned);
            const int chosen = static_cast<int>(
                CodeAt<PickFn>(0x004aecf0u)(static_cast<unsigned>(live)));

            const int bound = Global<int>(::nfs::attrib::LicensedTrackCountAddress());
            if (bound <= 0) {
                return;
            }

            const unsigned mask =
                At<unsigned>(Request(At<int>(self, 0x150)), 0x04);
            int seen = 0;
            int index = 0;
            int hit = -1;
            do {
                const unsigned probe = 1u << (index & 31);
                if ((mask & probe) != 0) {
                    if (chosen == seen) {
                        hit = index;
                        break;
                    }
                    ++seen;
                }
                ++index;
            } while (index < bound);

            if (hit < 0) {
                return;
            }

            const unsigned probe = 1u << (hit & 31);
            At<int>(Request(At<int>(self, 0x150)), 0x10) = hit;
            At<unsigned>(Request(At<int>(self, 0x150)), 0x04) ^= probe;
            if (At<unsigned>(Request(At<int>(self, 0x150)), 0x04) != 0) {
                return;
            }
            unsigned char* const refill = Request(At<int>(self, 0x150));
            At<unsigned>(refill, 0x04) =
                At<unsigned>(refill, 0x00) & 0x0fffffffu;
            At<unsigned>(Request(At<int>(self, 0x150)), 0x04) ^= probe;
            return;
        }

        {
            unsigned char* const done = Request(At<int>(self, 0x150));
            At<unsigned>(done, 0x04) =
                At<unsigned>(done, 0x00) & 0x0fffffffu;
            At<int>(Request(At<int>(self, 0x150)), 0x0c) = sentinel;
            At<int>(Request(At<int>(self, 0x150)), 0x10) = sentinel;
            At<unsigned>(Request(At<int>(self, 0x150)), 0x00) &= 0x0fffffffu;
            if (At<int>(self, 0x150) == sentinel) {
                return;
            }
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f4cd0, nfs::audio::AdvanceVoiceRequest_4f4cd0);
NFS_DIAGNOSTIC_CODE(0x004f4cd0, nfs::audio::AdvanceVoiceRequest_4f4cd0);
