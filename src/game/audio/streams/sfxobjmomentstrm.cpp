#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/state/listener_vectors.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/streams/sfxobj_momentstrm.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

#include <cstdint>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Reserve_4ea9b0(void* self, unsigned count);
void* Slot_6ff2d0(int index);
}  // namespace nfs::audio
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::world {
}  // namespace nfs::world


// SFXObj_MomentStrm, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace


}  // namespace nfs::audio

// 0x004F0CF0 -- slot 249 of vtable_00899664.
//
// thiscall with one stack argument and `ret 0x4` at 0x004F0F9D. The frame is
// `push ecx` -- one scratch word -- followed by the four saved registers, and
// the argument is read as a float by the `fsub DWORD PTR [esp+0xc]` at
// 0x004F0CF8. The second scratch slot is the incoming argument's own home:
// `fstp DWORD PTR [esp+0x18]` at 0x004F0EF3 writes over it once the value has
// been used, which is MSVC reusing the slot it no longer needs.
//
// Three things happen in order.
//
// The countdown at 0x00914358 loses the elapsed time. `fst` at 0x004F0CFF
// publishes the narrowed difference and keeps the wide one on the stack, and
// it is the wide one that is compared against 0.0f at 0x00890968; the clamp
// below is written as a word (`mov ds:0x914358,0x0`), so it goes through
// StoreWordAt while the publish stays a float store.
//
// Then the point at +0x550 is refreshed. With the byte at +0x588 set it comes
// from the three globals at 0x00914560; otherwise, when +0x58C names something
// 0x004B89D0 can find, it comes from +0x40 of that record. Both times the
// first component is a plain `mov` and the other two go through the
// coprocessor, so the first is copied as a word and the others as floats.
//
// The middle section only runs while +0x580 holds an id. It has two parts.
// The first, guarded by the byte at 0x00914354 and by +0x584 being set, walks
// the stride-8 table at 0x009144B0 for as many entries as 0x008EF998 says and
// asks whether the remembered record is still within 20.0f of one of them --
// its +0x08 against the first column and its +0x00 against the second, that
// one added rather than subtracted. Any hit sets the byte back to 1 and keeps
// everything; no hit lets go of the channel at +0x2C of the owner and clears
// +0x580, +0x584 and +0x58C. The second part clears +0x580 and +0x58C unless
// the owner is in state 5 and 0x004B21B0 agrees, and the owner is re-read
// after that call because it can change under it. Last, when +0x588 is clear,
// the distance from the point to 0x40 bytes into what 0x004BA5C0 finds for it
// is measured by 0x0045F340 -- which answers at full width, and the `fcomp`
// at 0x004F0E7F consumes that answer directly -- and anything past 120.0f
// drops the id and the channel.
//
// The tail is the search: for every entry of the table and every one of the
// +0x3C rows of 0x14 bytes at +0x34, a row whose id is not the one already
// held and which sits within 20.0f of the entry on both axes is offered to
// 0x004E8070 with the sum of the two squared gaps. The gaps are narrowed on
// the way to their slots and read back narrowed, which is why both live in
// `volatile float`. An accepted row is copied by hand -- four words, not a
// typed load -- and handed to 0x004F09C0 with its id, the byte at 0x00914354
// is set, and +0x584 remembers the row. Both loop bounds are re-read every
// iteration because the two calls can move them.

namespace nfs::audio {
namespace {

// core/field.h writes a field as a word; the reading side has no counterpart
// there, and these two fields are written as words and read as floats by the
// code around them.
inline unsigned LoadWord(void* base, unsigned offset) {
    unsigned word;
    __builtin_memcpy(&word, static_cast<unsigned char*>(base) + offset,
                     sizeof word);
    return word;
}

inline unsigned LoadWordAt(unsigned address) {
    return LoadWord(reinterpret_cast<void*>(address), 0);
}

// `fabs` -- one instruction, where GCC would otherwise reach for the library.
inline long double Magnitude(long double value) {
    long double answer;
    __asm__("fabs" : "=t"(answer) : "0"(value));
    return answer;
}

// 0x004B89D0 -- cdecl, one stack argument, bare `ret`; answers the record
// whose +0x230 matches, or null.
// 0x006FF2D0 -- cdecl, one stack argument, bare `ret`; answers an entry of the
// pair at 0x0099222C, or null past the end.
using OwnerFn = void*(int index);
// 0x004BA5C0 -- cdecl, one stack argument, bare `ret`; answers a record.
using PlaceFn = void*(const void* point);
// 0x0045F340 -- cdecl, two stack arguments, bare `ret`; the distance between
// two points, left in st(0) by `fsqrt` at 0x0045F368.
using DistanceFn = long double(const void* first, const void* second);
// 0x004E8070 -- thiscall, three stack arguments, `ret 0xc`; answers a byte.

// The sixteen bytes of a row, moved a word at a time by the original.
using Row = MomentPointWords;

// 0x004F09C0 -- thiscall, `ret 0x14`: the sixteen bytes by value and then the
// id, which is how 0x004F0F49's `sub esp,0x10` and the `push ecx` above it lay
// them out.


constexpr auto kCountdown = NFS_DATA_LOCATION(bss_00914358);  // float, the timer
constexpr auto kTouched = NFS_DATA_LOCATION(bss_00914354);    // byte
constexpr auto kEntries = NFS_DATA_LOCATION(data_008EF998);    // int, entries in the table
constexpr auto kNear = NFS_DATA_LOCATION(rdata_00897DFC);       // 20.0f
constexpr auto kFar = NFS_DATA_LOCATION(sharedFloat120);        // 120.0f
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);       // 0.0f
constexpr auto kPointX = NFS_DATA_LOCATION(bss_00914560);
constexpr auto kPointY = NFS_DATA_LOCATION(bss_00914560, 0x4);
constexpr auto kPointZ = NFS_DATA_LOCATION(bss_00914560, 0x8);

}  // namespace

void NFS_THISCALL SFXObj_MomentStrm_UpdateParams(void* self, float elapsed) {
    auto* const momentStrm = static_cast<::nfs::audio::SFXObj_MomentStrm*>(self);
    const long double remaining =
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kCountdown))) -
        static_cast<long double>(elapsed);
    Global<float>(NFS_LOCATION_ADDRESS(kCountdown)) = static_cast<float>(remaining);
    if (remaining < static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero)))) {
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kCountdown), 0u);
    }

    if (momentStrm->field_588 != 0) {
        ::nfs::StoreWord(self, 0x550, LoadWordAt(NFS_LOCATION_ADDRESS(kPointX)));
        const long double alongY = Global<float>(NFS_LOCATION_ADDRESS(kPointY));
        const long double alongZ = Global<float>(NFS_LOCATION_ADDRESS(kPointZ));
        momentStrm->field_554 = static_cast<float>(alongY);
        momentStrm->field_558 = static_cast<float>(alongZ);
    }

    const int named = momentStrm->field_58c;
    if (named != 0) {
        void* const record = ::nfs::audio::VehicleSoundState::Find(reinterpret_cast<void*>(named));
        if (record != nullptr) {
            ::nfs::StoreWord(self, 0x550, LoadWord(record, 0x40));
            const long double alongY = At<float>(record, 0x44);
            const long double alongZ = At<float>(record, 0x48);
            momentStrm->field_554 = static_cast<float>(alongY);
            momentStrm->field_558 = static_cast<float>(alongZ);
        }
    }

    void* const owner = ::nfs::Named<OwnerFn>(&::nfs::audio::Slot_6ff2d0)(0);

    if (momentStrm->field_580 != 0) {
        if (Global<unsigned char>(NFS_LOCATION_ADDRESS(kTouched)) != 0 &&
            momentStrm->field_584 != nullptr) {
            void* const held = momentStrm->field_584;
            const int entries = Global<int>(NFS_LOCATION_ADDRESS(kEntries));
            Global<unsigned char>(NFS_LOCATION_ADDRESS(kTouched)) = 0;

            bool kept = false;
            for (int index = 0; index < entries; ++index) {
                const auto& entry = ListenerCarPlanarPositions()[index];
                if (Magnitude(static_cast<long double>(entry.x) -
                              static_cast<long double>(At<float>(held, 0x8))) <
                    static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kNear)))) {
                    kept = true;
                    break;
                }
                if (Magnitude(static_cast<long double>(entry.y) +
                              static_cast<long double>(At<float>(held, 0x0))) <
                    static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kNear)))) {
                    kept = true;
                    break;
                }
            }

            if (kept) {
                Global<unsigned char>(NFS_LOCATION_ADDRESS(kTouched)) = 1;
            } else {
                reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(static_cast<unsigned char*>(At<void*>(owner, 0x2c)) + 4)->Stop();
                momentStrm->field_580 = 0;
                ::nfs::StoreWord(self, 0x584, 0);
                momentStrm->field_58c = 0;
            }
        }

        bool forget = true;
        if (At<int>(owner, 0x84) == 5) {
            if (reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(static_cast<unsigned char*>(At<void*>(owner, 0x2c)) + 4)->IsPlaying() !=
                0) {
                if (At<int>(owner, 0x84) == 5) {
                    forget = false;
                }
            }
        }
        if (forget) {
            momentStrm->field_580 = 0;
            momentStrm->field_58c = 0;
        }

        if (momentStrm->field_588 == 0) {
            void* const point = static_cast<unsigned char*>(self) + 0x550;
            void* const placed = ::nfs::CodeAt<PlaceFn>(0x004ba5c0u)(point);
            // ZPatchMW: 0x004F0E7A must not dereference a missing vehicle.
            const long double gap = !placed
                ? 99999.0L
                : ::nfs::CodeAt<DistanceFn>(0x0045f340u)(
                    point, static_cast<unsigned char*>(placed) + 0x40);
            if (gap > static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kFar)))) {
                momentStrm->field_580 = 0;
                reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(static_cast<unsigned char*>(At<void*>(owner, 0x2c)) + 4)->Stop();
            }
        }
    }

    if (Global<int>(NFS_LOCATION_ADDRESS(kEntries)) <= 0) {
        return;
    }

    int index = 0;
    do {
        if (momentStrm->field_3c > 0) {
            int row = 0;
            unsigned offset = 0;
            do {
                unsigned char* const rows = momentStrm->field_34;
                const int name = *reinterpret_cast<const int*>(rows + offset +
                                                              0x10);
                unsigned char* const here = rows + offset;
                if (name != momentStrm->field_580) {
                    const auto& entry = ListenerCarPlanarPositions()[index];

                    volatile float acrossSlot = static_cast<float>(Magnitude(
                        static_cast<long double>(entry.x) -
                        static_cast<long double>(At<float>(here, 0x8))));
                    const float across = acrossSlot;
                    volatile float alongSlot = static_cast<float>(Magnitude(
                        static_cast<long double>(entry.y) +
                        static_cast<long double>(At<float>(here, 0x0))));
                    const float along = alongSlot;

                    if (!(across > Global<float>(NFS_LOCATION_ADDRESS(kNear))) &&
                        !(along > Global<float>(NFS_LOCATION_ADDRESS(kNear)))) {
                        if (SFXObj_MomentStrm::ShouldPlay(
                                momentStrm, unsigned(name), 1, along * along + across * across) !=
                            0) {
                            unsigned char* const again =
                                momentStrm->field_34;
                            const int accepted = *reinterpret_cast<const int*>(
                                again + offset + 0x10);
                            Row carried;
                            __builtin_memcpy(&carried, again + offset,
                                             sizeof carried);
                            SFXObj_MomentStrm::StartPlayback(momentStrm, carried,
                                                               unsigned(accepted));
                            Global<unsigned char>(NFS_LOCATION_ADDRESS(kTouched)) = 1;
                            ::nfs::StoreWord(
                                self, 0x584,
                                momentStrm->field_34 + offset);
                        }
                    }
                }
                ++row;
                offset += 0x14;
            } while (row < momentStrm->field_3c);
        }
        ++index;
    } while (index < Global<int>(NFS_LOCATION_ADDRESS(kEntries)));
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
struct MomentStreamMarker {
    std::int32_t nameId;
    std::uint32_t tag;
};
static_assert(sizeof(MomentStreamMarker) == 8);
constexpr unsigned kMomentStreamMarkerCount = 15;

constexpr MomentStreamMarker kMomentStreamMarkers[] = {
    {1, 0xa1794c23u},
    {2, 0xc4c2230eu},
    {15, 0xc4c2230eu},
    {4, 0xec97c63au},
    {5, 0x375065d3u},
    {6, 0xc2234d09u},
    {7, 0x4291b502u},
    {8, 0x8cf8029cu},
    {9, 0xe54952a5u},
    {10, 0x017d41e5u},
    {17, 0x260df980u},
    {19, 0xf2a1800eu},
    {20, 0x549d3924u},
    {16, 0x4702a79eu},
    {18, 0x2e44c2e3u},
};
static_assert(sizeof(kMomentStreamMarkers) ==
              kMomentStreamMarkerCount * sizeof(MomentStreamMarker));

inline const volatile MomentStreamMarker& MomentStreamMarkerAt(unsigned row) {
    return kMomentStreamMarkers[row];
}

inline void* Byte_4f3fd0(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// Slots +0x38, +0x3C, +0x40 of the stream object: thiscall, one word.
using Fill_4f3fd0Fn = void NFS_THISCALL(void* self, void* out);
// Slot +0x8 of the vector: frees (block, capacity), thiscall.
using Free_4f3fd0Fn = void NFS_THISCALL(void* self, void* block,
                                        unsigned capacity);
// Slot +0xC of the vector: advised capacity for `wanted`, thiscall.
using Next_4f3fd0Fn = unsigned NFS_THISCALL(void* self, unsigned wanted);
// 0x004EA9B0 -- reserve, thiscall, `ret 0x4`.
using Reserve_4f3fd0Fn = void NFS_THISCALL(void* self, unsigned count);
// 0x00445630 -- cdecl, marker name of an id.
using Name_4f3fd0Fn = const char*(int id);
// 0x00460BF0 -- bStringHash, cdecl.
using Hash_4f3fd0Fn = unsigned(const char* text);
// 0x00727170 -- cdecl, two words: number of markers with the hash.
using Count_4f3fd0Fn = int(int zero, unsigned hash);
// 0x00727300 -- GetTrackPositionMarker, cdecl, two words.
using Marker_4f3fd0Fn = void*(unsigned hash, int index);

// 0x004F3FD0, 434 bytes. SFXObj_MomentStrm::InitSFX (slot 247 of
// vtable_00899664). Sets the view's +0x3C, lets the stream +0x540 fill the
// three blocks +0x550/+0x560/+0x570 (slots +0x38/+0x3C/+0x40), registers
// the object with the sound manager (0x004B8F80: 0, 6, 0), clears
// 0x00914358, empties the vector at +0x30 (count +0xC, block +0x4 given
// back through slot +0x8 with the capacity +0x8). Then for each of the
// fifteen (id, tag) pairs at 0x008F20B0 whose marker name is not empty,
// every track marker with that name's hash is appended as a 0x14-byte
// record (-z (+0x14, `fstp` at 0x004F40DD), +0x18, +0x10, 1.0f, tag),
// growing by slot +0xC and 0x004EA9B0 once full. Thiscall, bare `ret`.
void NFS_THISCALL InitSFX_4f3fd0(void* self) {
    auto* const momentStrm = static_cast<::nfs::audio::SFXObj_MomentStrm*>(self);
    void* const view = momentStrm->field_10;
    if (view != nullptr) {
        At<int>(view, 0x3cu) = 1;
    }
    void* stream = momentStrm->field_540;
    Slot<Fill_4f3fd0Fn>(stream, 0x38u)(stream, Byte_4f3fd0(self, 0x550u));
    stream = momentStrm->field_540;
    Slot<Fill_4f3fd0Fn>(stream, 0x3cu)(stream, Byte_4f3fd0(self, 0x560u));
    stream = momentStrm->field_540;
    Slot<Fill_4f3fd0Fn>(stream, 0x40u)(stream, Byte_4f3fd0(self, 0x570u));
    AudioSystem::Current()->AttachObject(self, 0, 6);

    void* const vec = Byte_4f3fd0(self, 0x30u);
    Global<int>(NFS_AT(bss_00914358)) = 0;
    if (At<int>(vec, 0xcu) > 0) {
        At<int>(vec, 0xcu) = 0;
    }
    void* const block = At<void*>(vec, 0x4u);
    if (block != nullptr) {
        Slot<Free_4f3fd0Fn>(vec, 0x8u)(vec, block, At<unsigned>(vec, 0x8u));
        ::nfs::StoreWord<void*>(vec, 0x4u, nullptr);
        At<unsigned>(vec, 0x8u) = 0;
        At<unsigned>(vec, 0xcu) = 0;
    }

    for (unsigned row = 0; row < kMomentStreamMarkerCount; ++row) {
        // Native reads the tag only after the per-marker lookup succeeds.
        const auto& markerDefinition = MomentStreamMarkerAt(row);
        const char* const name = ::nfs::CodeAt<Name_4f3fd0Fn>(0x00445630u)(
            markerDefinition.nameId);
        if (*name == '\0') {
            continue;
        }
        const unsigned hash =
            ::nfs::Named<Hash_4f3fd0Fn>(&::nfs::str::Hash)(name);
        const int markers =
            ::nfs::CodeAt<Count_4f3fd0Fn>(0x00727170u)(0, hash);
        for (int index = 0; index < markers; ++index) {
            void* const marker =
                ::nfs::CodeAt<Marker_4f3fd0Fn>(0x00727300u)(hash, index);
            if (marker == nullptr) {
                continue;
            }
            volatile float negated = -At<float>(marker, 0x14u);
            const unsigned tag = markerDefinition.tag;
            const unsigned second = At<unsigned>(marker, 0x18u);
            const unsigned third = At<unsigned>(marker, 0x10u);
            const unsigned count = At<unsigned>(vec, 0xcu);
            if (count >= At<unsigned>(vec, 0x8u)) {
                const unsigned wanted =
                    Slot<Next_4f3fd0Fn>(vec, 0xcu)(vec, count + 1u);
                ::nfs::Named<Reserve_4f3fd0Fn>(&::nfs::audio::Reserve_4ea9b0)(vec, wanted);
            }
            unsigned* const record =
                At<unsigned*>(vec, 0x4u) + At<unsigned>(vec, 0xcu) * 5u;
            if (record != nullptr) {
                const float value = negated;
                record[0] = __builtin_bit_cast(unsigned, value);
                record[1] = second;
                record[2] = third;
                record[3] = 0x3f800000u;
                record[4] = tag;
            }
            At<unsigned>(vec, 0xcu) = At<unsigned>(vec, 0xcu) + 1u;
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f0cf0, nfs::audio::SFXObj_MomentStrm_UpdateParams);
NFS_DIAGNOSTIC_CODE(0x004f0cf0, nfs::audio::SFXObj_MomentStrm_UpdateParams);
NFS_BIND_CODE(0x004f3fd0, nfs::audio::InitSFX_4f3fd0);
NFS_DIAGNOSTIC_CODE(0x004f3fd0, nfs::audio::InitSFX_4f3fd0);
