#include "game/race/session/session_race_settings.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void* FindByCode_722840(int code);
}  // namespace nfs::world



// PublishRaceFields, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

}  // namespace

// 0x0057EA20. Spreads the record of the event that is about to start over the
// block of loose globals at 0x00904FB8..0x00905018, which is where the rest of
// the front end reads it from.
//
// The record is the one the index at +0x18 of the object at 0x0091CF90 picks
// out of the array of twenty-four-byte entries that starts at +0x1C of it. The
// original recomputes that index twice more at the end rather than keeping the
// pointer, and reaches +0x20 and +0x21 of the entry -- four and five bytes past
// the field at +0x1C the pointer was built on. It is written the same way here.
//
// The pair of bytes at 0x00904FEC and 0x00904FED is a count and the same count
// less one, both taken as bytes and both allowed to wrap: the original adds two
// bytes with `add dl,cl` and never widens.
void PublishRaceFields_57ea20() {
    auto& settings = ::nfs::race::SessionRaceSettings::Current();
    void* const race = Global<void*>(NFS_AT(bss_0091CF90));
    const unsigned index = At<unsigned>(race, 0x18);
    void* const entry =
        static_cast<unsigned char*>(race) + index * 24u + 0x1c;

    const unsigned mode = At<unsigned char>(race, 0x0);
    settings.unk_24 = mode;
    if (mode == 1) {
        settings.unk_28 = At<unsigned char>(entry, 0x7);
    } else {
        settings.unk_28 = 0;
    }
    settings.unk_14 = 1;
    settings.unk_8 = At<unsigned char>(entry, 0xa);

    const unsigned char laps = At<unsigned char>(entry, 0x7);
    const unsigned char step = static_cast<unsigned char>(mode);
    settings.unk_34 =
        static_cast<unsigned char>(laps + step);
    settings.unk_35 =
        static_cast<unsigned char>(static_cast<unsigned char>(laps + step) - 1);

    settings.unk_5c = At<unsigned char>(entry, 0x8);
    settings.unk_60 = At<unsigned char>(entry, 0xb);
    settings.unk_36 =
        At<unsigned char>(At<void*>(race, 0x10), 0x3a);

    settings.lapCount = *(static_cast<unsigned char*>(race) +
                                      At<unsigned>(race, 0x18) * 24u + 0x20);
    settings.trackCode = 0x7d0;
    settings.unk_4 = *(static_cast<unsigned char*>(race) +
                                      At<unsigned>(race, 0x18) * 24u + 0x21);

    void* const owner = ::nfs::Named<void*(int)>(&::nfs::world::FindByCode_722840)(0x7d0);
    settings.unk_18 = static_cast<unsigned>(At<signed char>(owner, 0x85));

    void* const block = &settings;
    ::nfs::CodeAt<void NFS_THISCALL(void*, int)>(0x00733c20u)(block, 0);
    ::nfs::CodeAt<void NFS_THISCALL(void*, int)>(0x00733c20u)(block, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057ea20, nfs::frontend::PublishRaceFields_57ea20);
NFS_DIAGNOSTIC_CODE(0x0057ea20, nfs::frontend::PublishRaceFields_57ea20);
