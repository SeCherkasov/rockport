#include "game/world/roads/current_track.h"
#include "game/runtime/flow/manager.h"
#include "game/world/streaming/track_streamer_region.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/weather/time_of_day.h"
#include "game/init/track_loader.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str
namespace nfs::world {
}  // namespace nfs::world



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

}  // namespace

// 0x00659530, 161 bytes. Begins loading the track: the stream file name
// "TRACKS\STREAM%s..." (0x008A8CF4) of the current track (name at +0x40 of
// the record at 0x009A3A20), turned into its time-of-day variant by
// GetTODFilename (0x0064B3B0), then TrackStreamer::InitRegion
// (0x0072C070 on 0x009AA9D0, thiscall, ret 0x8) with a split-screen flag:
// bit 4 of +0x12C and mode 2 in the settings at 0x0091CF90. Clears the
// pending flag at 0x00925E84 and arms the game-flow step at 0x00925E70
// (0x00666FA0, "BeginGameFlowLoadTrack" 0x008A8CDC). Cdecl, bare ret.
void NFS_THISCALL BeginLoadTrack_659530(void* /*self*/) {
    using FormatFn = int(char* out, const char* format, ...);
    using NameFn = void(unsigned time, char* name, char* converted);
    char name[0x40];
    char converted[0x40];
    ::nfs::Named<FormatFn>(&::nfs::str::Format)(
        name, reinterpret_cast<const char*>(NFS_AT(rdata_008A8CF4)),
        ::nfs::world::CurrentTrackRecord()->Name());
    const unsigned time = TimeOfDay::Current();
    ::nfs::CodeAt<NameFn>(0x0064b3b0u)(time, name, converted);
    char* const settings = Global<char*>(NFS_AT(bss_0091CF90));
    int split = 0;
    if ((At<unsigned char>(settings, 0x12cu) & 4u) != 0u &&
        At<unsigned char>(settings, 0x0u) == 2u) {
        split = 1;
    }
    ::nfs::world::InitializeTrackRegion(
        &::nfs::world::TrackStreamer::Current(),
        converted, static_cast<unsigned>(split));
    if (Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) != 0u) {
        Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) = 0u;
    }
    Global<unsigned>(NFS_AT(publishedGameFlow)) = reinterpret_cast<unsigned>(&::nfs::init::TrackLoader::GlobalCallback);
    Global<unsigned>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, stepName))) = NFS_AT(rdata_008A8CDC);
    Global<unsigned>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, stepArgument))) = 0u;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00659530, nfs::world::BeginLoadTrack_659530);
NFS_DIAGNOSTIC_CODE(0x00659530, nfs::world::BeginLoadTrack_659530);
