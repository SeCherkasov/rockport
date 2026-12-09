#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/world/roads/wroadnav.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// 0x007755A0 -- carry the owner forward along the road graph by the distance
// it has left, hopping from link to link until the distance runs out.
//
// thiscall over two stack words (`ret 0x8` at 0x007759E6): the distance, a
// float, and the heading it wants to keep, three floats behind a pointer. The
// one caller in the image is 0x0077BBA0, and it reads nothing back -- `push
// ebx` at 0x0077BC86 and `pop esi` at 0x0077BCC1 -- so the answer is void.
//
// The road graph uses these packed segment and junction records:
// 0x009B38C0 holds a pointer to the link records, 0x16 bytes apiece, and the
// signed word at self+0x8E says which one the owner is on. Bytes +0x10..+0x12
// and +0x13..+0x15 of a record are the two directions the link can be walked
// in, a byte per axis over 1/127 -- +1/127 at 0x00890BF0 and -1/127 at
// 0x008B5B30, the same pair ai/tables.cpp reads out of the same records.
//
// One turn of the loop is one link:
//
//   span       the distance between the two ends the owner has cached, at
//              self+0xC8 and self+0xD4, through the square root at 0x005C5E80;
//              a span under a hundredth counts as a hundredth, because it is
//              about to be divided by. The test is `test ah,0x41` with `jne`
//              at 0x00775615, so only an ordered "0.01 is greater" takes the
//              floor and an unmeasurable span is left as it is.
//   ratio      how much of that span the distance left over covers.
//   reach      the length of the heading, also through 0x005C5E80. It is asked
//              for on every turn but only looked at on one path.
//
// When the ratio plus the progress already made, self+0x90, does not pass one,
// the link the owner is on still holds the whole move and the loop ends. That
// is `test ah,0x41` with `jnp` at 0x0077567F: the ordered "less or equal"
// leaves, and "greater" and "unmeasurable" stay in the loop.
//
// Otherwise the owner walks off the end of this link and 0x00774430 or
// 0x00774C50 is asked which link it walks onto. Which of the two, and what
// heading they are given, is self+0x78:
//
//   2, with a heading of no length   the link's own direction, taken out of
//                                    the record and turned around when the
//                                    owner sits at the near end
//   2 or 3                           the caller's heading
//   1                                the caller's heading, and 0x00774C50
//   anything else                    nobody is asked, and the link stays
//
// If neither the link nor the end the owner sits at moved, the walk is over:
// self+0x2C0 is raised, and for kind 1 the body returns then and there. For
// every other kind it goes on and refreshes the link anyway.
//
// The refreshers are the four seatonlink.cpp runs, in the same order, and
// which of them see the new carried value depends on the byte 0x00774430
// writes: when the answer is a link the owner has not been on, the far end is
// pulled down onto the near one, the two other pairs behind self+0x55 with it,
// and the value the chooser carried across is published to self+0x2C4,
// +0x2CC and +0x2C8. When it is the same link, the refreshers get what was
// already there and nothing is published.
//
// The tail is the interesting arithmetic. `fst` at 0x0077594D and 0x00775953
// stores without popping twice over, so the test against nought is made on the
// full width of the register stack while the clamp against one is made on the
// narrowed cell -- the two have to be written as two values. The clamp is
// `test ah,0x5` with `jnp` at 0x0077597B, which lets only an ordered "less"
// keep its value.


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool NFS_THISCALL AdvanceLerpTimer(void* self, float step);
}  // namespace nfs::math


namespace nfs::world {
namespace {
using RawWord = unsigned __attribute__((may_alias));
unsigned ReadWord(const volatile float& value) { return *reinterpret_cast<const volatile RawWord*>(&value); }
void WriteWord(float& value, unsigned word) { *reinterpret_cast<volatile RawWord*>(&value) = word; }


template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// 0x005C5E80 is `fld DWORD PTR [esp+0x4]; fsqrt; ret` -- cdecl, and the answer
// is left on the register stack at its full width. The first of the two calls
// here compares it before narrowing it (0x00775605), so the declaration has to
// be wide or GCC puts a rounding pair in front of the comparison.

// 0x007660A0, thiscall over one float (`ret 0x4`). The answer is in al alone,
// and the body writes neither ecx nor the rest of eax -- which is why the call
// at 0x007759AB carries the object over from 0x00775990 without saying so.
using CarryFn = bool NFS_THISCALL(void* self, float step);

// 0x0076F4A0, 0x0076F140, 0x00765C30 and 0x007753E0 -- the refreshers, with
// the signatures seatonlink.cpp gives them.

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);
constexpr auto kFloor = NFS_DATA_LOCATION(earlySharedFloat0p01);
constexpr auto kForward = NFS_DATA_LOCATION(earlySharedFloatOneOver127);
constexpr auto kBackward = NFS_DATA_LOCATION(roadDirectionReverseByteScale);

inline void* LinkAt(short index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16;
}

// A byte of a link record as a fraction of one, either way round.
inline float Axis(const void* link, unsigned offset, unsigned scale) {
    return static_cast<float>(
               *(reinterpret_cast<const signed char*>(link) + offset)) *
           Constant(scale);
}

}  // namespace

void WRoadNav::AdvanceAlongLink(unsigned distanceWord, const float* heading) {
    unsigned remainingWord = distanceWord;
    void* link = nullptr;
    float ratio = 0.0f;

    for (;;) {
        const short index = this->segmentIndex;
        link = LinkAt(index);

        const long double dx =
            Wide(this->field_d4) - this->field_c8;
        const long double dy =
            Wide(this->field_d8) - this->field_cc;
        const long double dz =
            Wide(this->field_dc) - this->field_d0;
        volatile float squaredSpan =
            static_cast<float>(dz * dz + dy * dy + dx * dx);
        const long double span =
            ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squaredSpan);

        volatile float spanSlot;
        if (Constant(NFS_LOCATION_ADDRESS(kFloor)) > span) {
            spanSlot = 0.01f;
        } else {
            spanSlot = static_cast<float>(span);
        }
        const float travelled = spanSlot;

        volatile float ratioSlot =
            static_cast<float>(Wide(__builtin_bit_cast(float, remainingWord)) / travelled);
        ratio = ratioSlot;

        const long double hx = heading[0];
        const long double hy = heading[1];
        const long double hz = heading[2];
        volatile float squaredReach =
            static_cast<float>(hx * hx + hy * hy + hz * hz);
        volatile float reachSlot = static_cast<float>(
            ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squaredReach));
        const float reach = reachSlot;

        if (Wide(ratio) + this->segmentProgress <= Constant(NFS_LOCATION_ADDRESS(kOne))) {
            break;
        }

        ::nfs::Named<CarryFn>(&::nfs::math::AdvanceLerpTimer)(
            this, static_cast<float>(
                      (Wide(Constant(NFS_LOCATION_ADDRESS(kOne))) - this->segmentProgress) *
                      travelled));

        float carried = this->laneOffset;
        const signed char mirrored = reinterpret_cast<signed char&>(this->segmentEnd);
        const int kind = this->navigationMode;
        signed char fresh = 0;
        unsigned short picked;

        if (kind == 2 && reach == Constant(NFS_LOCATION_ADDRESS(kZero))) {
            // The link's own direction, and it is the near end that decides
            // which of the two byte triples is read and whether the answer is
            // turned around afterwards.
            float turn[3];
            if (mirrored != 0) {
                turn[0] = Axis(link, 0x10, NFS_LOCATION_ADDRESS(kBackward));
                turn[1] = Axis(link, 0x11, NFS_LOCATION_ADDRESS(kBackward));
                turn[2] = Axis(link, 0x12, NFS_LOCATION_ADDRESS(kBackward));
            } else {
                turn[0] = Axis(link, 0x13, NFS_LOCATION_ADDRESS(kForward));
                turn[1] = Axis(link, 0x14, NFS_LOCATION_ADDRESS(kForward));
                turn[2] = Axis(link, 0x15, NFS_LOCATION_ADDRESS(kForward));
                turn[0] = -turn[0];
                turn[1] = -turn[1];
                turn[2] = -turn[2];
            }
            picked = static_cast<unsigned short>(ChooseNextSegment(
                this, turn, &carried, &reinterpret_cast<signed char&>(this->segmentEnd), &fresh));
        } else if (kind == 2 || kind == 3) {
            picked = static_cast<unsigned short>(ChooseNextSegment(
                this, heading, &carried, &reinterpret_cast<signed char&>(this->segmentEnd), &fresh));
        } else if (kind == 1) {
            picked = static_cast<unsigned short>(ChooseTrafficSegment(
                this, heading, &carried, &reinterpret_cast<signed char&>(this->segmentEnd), &fresh));
        } else {
            picked = static_cast<unsigned short>(index);
        }

        const short chosen = static_cast<short>(picked);
        if (this->segmentIndex == chosen &&
            reinterpret_cast<signed char&>(this->segmentEnd) == mirrored) {
            this->field_2c0 = 1;
            if (this->navigationMode == 1) {
                return;
            }
        }

        const signed char landed = fresh;
        this->segmentIndex = chosen;
        void* const next = LinkAt(chosen);

        if (landed != 0) {
            ::nfs::CopyWords(&field_d4, &field_c8, 3);
            if (reinterpret_cast<signed char&>(this->trailEnabled) != 0) {
                ::nfs::CopyWords(unk_104, unk_f8, 3);
                ::nfs::CopyWords(unk_134, unk_128, 3);
            }
            SetBoundPos(next, ReadWord(carried), 0);
            this->laneOffset = carried;
            this->laneTarget = carried;
            this->laneStart = carried;
            SetControlPos(next, 1);
            SetControlPos(next, 0);
            RebuildSplines(next);
        } else {
            RefreshBothEnds(next);
        }

        volatile float leftSlot = static_cast<float>(
            (Wide(ratio) - (Wide(Constant(NFS_LOCATION_ADDRESS(kOne))) - this->segmentProgress)) *
            travelled);
        ::nfs::CopyWords(position, &field_d4, 3);
        remainingWord = ReadWord(leftSlot);
        WriteWord(segmentProgress, 0u);
    }

    const long double reached = Wide(ratio) + this->segmentProgress;
    this->segmentProgress = static_cast<float>(reached);
    volatile float reachedSlot = static_cast<float>(reached);
    const float progress = reachedSlot;

    float settled;
    if (reached > Constant(NFS_LOCATION_ADDRESS(kZero))) {
        settled = progress;
        if (!(progress < Constant(NFS_LOCATION_ADDRESS(kOne)))) {
            settled = Constant(NFS_LOCATION_ADDRESS(kOne));
        }
    } else {
        settled = Constant(NFS_LOCATION_ADDRESS(kZero));
    }
    this->segmentProgress = settled;

    if (::nfs::Named<CarryFn>(&::nfs::math::AdvanceLerpTimer)(this, __builtin_bit_cast(float, remainingWord))) {
        RefreshBothEnds(link);
    }
    EvaluateSplines(link);
}

}  // namespace nfs::world


namespace nfs::world {
void WRoadNav::RefreshBothEnds(void* link) {
    const float held = laneOffset;
    SetBoundPos(link, ReadWord(held), 0);
    SetBoundPos(link, ReadWord(held), 1);
    SetControlPos(link, 1);
    SetControlPos(link, 0);
    RebuildSplines(link);
}

void WRoadNav::Advance(unsigned distanceWord, const float* heading, unsigned speedWord) {
    if (field_50 == 0) return;
    float step = 3.0f;
    const float speed = __builtin_bit_cast(float, speedWord);
    if (speed > 0.0f) {
        const long double scaled = static_cast<long double>(speed) * NFS_OBJ(rdata_008B5D50);
        float rounded;
        // 0x77BBD4 stores float32 but compares the same extended product.
        asm volatile("fsts %0" : "=m"(rounded) : "t"(scaled) : "memory");
        if (scaled < 3.0f) step = 1.0f > rounded ? 1.0f : rounded;
    }
    if (trailEnabled == 0 || cookieTrail == nullptr) {
        AdvanceAlongLink(distanceWord, heading);
        return;
    }
    // The untracked path forwards the distance as raw bits. Read it as a
    // float only after this gate, as at 0x77BBFF; an early x87 load would
    // quiet a signalling NaN before AdvanceAlongLink's first callback.
    const volatile unsigned trackedDistanceWord = distanceWord;
    float remaining = __builtin_bit_cast(float, trackedDistanceWord);
    if (!(remaining > 0.0f)) return;
    volatile float chunkSlot = static_cast<long double>(step) * NFS_OBJ(sharedFloat1p1);
    const float chunk = chunkSlot;
    do {
        const float travelled = chunk < remaining ? chunk : remaining;
        AdvanceAlongLink(ReadWord(travelled), heading);
        UpdateCookieTrail(ReadWord(step));
        const long double difference = static_cast<long double>(remaining) - travelled;
        // 0x77BC96: the next iteration reads float32; this test sees wide ST0.
        asm volatile("fsts %0" : "=m"(remaining) : "t"(difference) : "memory");
        if (!(difference > 0.0f)) break;
    } while (true);
}
}
