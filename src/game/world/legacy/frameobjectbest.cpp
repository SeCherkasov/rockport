#include "game/world/streaming/track_streaming_prediction.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/legacy/rain.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// Two of the same subsystem: the reset of a large per-frame object, and the
// pick of the highest-scoring record out of the list that object holds.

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

}  // namespace

// 0x00749DC0. thiscall, two stack arguments, `ret 0x8`, and it answers with the
// object itself -- `mov eax,esi` on the way out.
//
// Two sub-objects at +0x34D0 and +0x3570 are handed to 0x006C0A30 (thiscall,
// nothing on the stack); the original writes that as a two-turn loop stepping
// by 0xA0, and it is written out here because the two addresses are what the
// original names.
//
// The second argument selects an unchecked word from +0x36A4. The two fixed
// words at +0x36A4 and +0x36A8 are cleared first; selectors 0 and 1 overwrite
// those words with 1.0f. Other selectors are not clamped. The first argument
// is copied unchanged into the pointer storage at +0x288.
//
// The float constants are written as the words the original moves: 0x3F800000
// is 1.0f and 0x3DCCCCCD is 0.1f. Nothing in this body reads any of these
// fields back, so there is no type to pun.
//
// The two byte runs are filled with the values the original holds in cl and dl
// across the whole tail: sixteen bytes of 0x80 at +0x3550, and four groups of
// 0x64,0x64,0x64,0x1C at +0x35F0. Both are written out rather than looped: a
// loop at -O3 becomes `memset`, and the original makes no call there.
void* NFS_THISCALL ResetFrameObject_749dc0(void* self, unsigned first,
                                           unsigned selector) {
    unsigned char* const object = static_cast<unsigned char*>(self);

    ::nfs::CodeAt<void NFS_THISCALL(void*)>(0x0073cd30u)(self);
    ::nfs::CodeAt<void NFS_THISCALL(void*)>(0x006c0a30u)(object + 0x34d0);
    ::nfs::CodeAt<void NFS_THISCALL(void*)>(0x006c0a30u)(object + 0x3570);

    Write<unsigned>(object, offsetof(Rain, field_36a0), 0u);
    Write<unsigned>(object, offsetof(Rain, field_28c), 0u);

    unsigned shared;
    __builtin_memcpy(&shared, reinterpret_cast<const void*>(NFS_AT(bss_009B0A3C)),
                     sizeof shared);
    Write<unsigned>(object, offsetof(Rain, field_290), shared);

    const unsigned one = 0x3f800000u;
    const unsigned tenth = 0x3dcccccdu;

    Write<unsigned>(object, offsetof(Rain, field_36a4), 0u);
    Write<unsigned>(object, offsetof(Rain, field_36a8), 0u);
    Write<unsigned>(object, offsetof(Rain, field_36a4) + selector * 4, one);
    Write<unsigned>(object, offsetof(Rain, field_288), first);

    Write<unsigned>(object, offsetof(Rain, field_3514), one);
    Write<unsigned>(object, offsetof(Rain, field_351c), one);

    Write<unsigned char>(object, offsetof(Rain, field_3550), 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3550) + 1, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3550) + 2, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3550) + 3, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554), 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 1, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 2, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 3, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 4, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 5, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 6, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 7, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 8, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 9, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 10, 0x80);
    Write<unsigned char>(object, offsetof(Rain, field_3554) + 11, 0x80);

    Write<unsigned>(object, offsetof(Rain, field_35b4), one);
    Write<unsigned>(object, offsetof(Rain, field_35bc), one);

    Write<unsigned>(object, offsetof(Rain, field_3518), tenth);
    Write<unsigned>(object, offsetof(Rain, field_3520), tenth);
    Write<unsigned>(object, offsetof(Rain, field_35b8), tenth);
    Write<unsigned>(object, offsetof(Rain, field_35c0), tenth);

    Write<unsigned>(object, offsetof(Rain, field_234), 0u);
    Write<unsigned>(object, offsetof(Rain, field_238), 0u);
    Write<unsigned>(object, offsetof(Rain, field_3510), 0u);
    Write<unsigned>(object, offsetof(Rain, field_3524), 0u);
    Write<unsigned>(object, offsetof(Rain, field_3528), 0u);
    Write<unsigned>(object, offsetof(Rain, field_352c), 0u);
    Write<unsigned>(object, offsetof(Rain, field_35b0), 0u);
    Write<unsigned>(object, offsetof(Rain, field_35c4), 0u);
    Write<unsigned>(object, offsetof(Rain, field_35c8), 0u);
    Write<unsigned>(object, offsetof(Rain, field_35cc), 0u);
    Write<unsigned>(object, offsetof(Rain, field_34a8), 0u);
    Write<unsigned>(object, offsetof(Rain, field_34ac), 0u);
    Write<unsigned>(object, offsetof(Rain, field_34b0), 0u);
    Write<unsigned>(object, offsetof(Rain, field_23c), 0u);
    Write<unsigned>(object, offsetof(Rain, field_240), 0u);
    Write<unsigned>(object, offsetof(Rain, field_280), 0u);

    Write<unsigned>(object, offsetof(Rain, field_33d8), 0xffffffffu);

    Write<unsigned char>(object, offsetof(Rain, field_35f0), 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 1, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 2, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 3, 0x1c);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 4, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 5, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 6, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 7, 0x1c);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 8, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 9, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 10, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 11, 0x1c);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 12, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 13, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 14, 0x64);
    Write<unsigned char>(object, offsetof(Rain, field_35f0) + 15, 0x1c);

    return self;
}

// 0x0072C410. thiscall, no stack arguments, `ret`, and it answers the record
// that scored highest -- null when the list at +0x2C4 is empty, because the
// original leaves the zero it cleared eax with.
//
// Before anything else the word at 0x00925968 is copied to 0x009AE354; that
// happens whether or not there is a list to walk.
//
// A record's signed word at +8 is split by 100 -- the original does it with the
// reciprocal 0x51EB851F, an arithmetic shift by five and the sign correction,
// which is signed division by 100 -- and the quotient biased by 0x40 and read
// as a signed byte names a class. Four classes, 'U', 'W', 'X' and 'Y', are
// special-cased; 'A' through 'T' are scored; anything else scores nothing.
//
// The ordinary score is what 0x00728430 answers for the record against the
// block at +0xC0, and, when the byte at +0xB0 is set, the smaller of that and
// what it answers against the block at +0x124. It is then turned into
// (5*score + 50)*2 -- and a result of exactly zero, which the negative scores
// can produce, skips the last step.
//
// The special classes score 2 by default, 1 when the record's raw word is
// 0x9C4, 0x8FC or 0x960, and 10000 when the object's mode at +0x188 is 1 or 3,
// the matching test at 0x007218E0 or 0x00721910 agrees about the raw word, the
// record's kind at +0xC is 4, and the byte at +0xB0 is clear. They do not get
// the (5x+50)*2 scaling: the original jumps past it.
//
// Every path that reaches the last step adds one more unless the record's kind
// at +0xC is 3 or 4. The winner is the first record with a strictly higher
// score, so ties keep the earlier one.
void* NFS_THISCALL PickBestRecord_72c410(void* self) {
    unsigned char* const object = static_cast<unsigned char*>(self);

    unsigned carried;
    __builtin_memcpy(&carried, reinterpret_cast<const void*>(NFS_AT(bss_00925968)),
                     sizeof carried);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(bss_009AE354)), &carried,
                     sizeof carried);

    const int count = Read<int>(object, 0x2c0);
    if (count <= 0) {
        return nullptr;
    }

    unsigned char* best = nullptr;
    int best_score = 0;

    for (int index = 0; index < Read<int>(object, 0x2c0); ++index) {
        unsigned char* const record =
            Read<unsigned char*>(object, 0x2c4 + index * 4);

        const short raw = Read<short>(record, 8);
        const int hundreds = static_cast<int>(raw) / 100;
        const signed char letter = static_cast<signed char>(hundreds + 0x40);

        int score = 0;
        bool scaled = false;
        bool reaches_tail = true;

        if (letter == 0x59 || letter == 0x57 || letter == 0x58 ||
            letter == 0x55) {
            score = 2;
            if (raw == 0x9c4 || raw == 0x8fc || raw == 0x960) {
                score = 1;
            } else {
                const int mode = Read<int>(object, 0x188);
                bool matched = false;
                if (mode == 1) {
                    matched = ::nfs::CodeAt<unsigned char(int)>(0x007218e0u)(
                                  raw) != 0;
                } else if (mode == 3) {
                    matched = ::nfs::CodeAt<unsigned char(int)>(0x00721910u)(
                                  raw) != 0;
                }
                if (matched && Read<int>(record, 0xc) == 4 &&
                    Read<unsigned char>(object, 0xb0) == 0) {
                    score = 0x2710;
                }
            }
        } else if (letter >= 0x41 && letter <= 0x54) {
            scaled = true;
            score = ScoreTrackStreamingMotion(reinterpret_cast<TrackStreamerSectionPrefix*>(record),
                        reinterpret_cast<TrackStreamingMotion*>(object + 0xc0), 1u);
            if (Read<unsigned char>(object, 0xb0) != 0) {
                const int other =
                    ScoreTrackStreamingMotion(reinterpret_cast<TrackStreamerSectionPrefix*>(record),
                        reinterpret_cast<TrackStreamingMotion*>(object + 0x124), 1u);
                if (other < score) {
                    score = other;
                }
            }
        } else {
            // No class at all: the original jumps straight to the compare with
            // edi still zero, past the scaling and past the increment.
            score = 0;
            reaches_tail = false;
        }

        if (scaled) {
            score = (score + score * 4 + 0x32) * 2;
            reaches_tail = score != 0;
        }

        if (reaches_tail) {
            const int kind = Read<int>(record, 0xc);
            if (kind != 3 && kind != 4) {
                ++score;
            }
        }

        if (score > best_score) {
            best = record;
            best_score = score;
        }
    }

    return best;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00749dc0, nfs::world::ResetFrameObject_749dc0);
NFS_DIAGNOSTIC_CODE(0x00749dc0, nfs::world::ResetFrameObject_749dc0);
NFS_BIND_CODE(0x0072c410, nfs::world::PickBestRecord_72c410);
NFS_DIAGNOSTIC_CODE(0x0072c410, nfs::world::PickBestRecord_72c410);
