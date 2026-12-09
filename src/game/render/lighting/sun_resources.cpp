#include "game/render/lighting/sun_resources.h"
#include "game/world/weather/time_of_day.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);

static_assert(sizeof(void*) == 4);
constinit void* volatile SunResources::flareTextures_[FlareTextureCount]{};

void SunResources::SelectTrackSun() {
    // Hash the default name before querying time; both calls may change state.
    unsigned key = ::nfs::str::Hash(
        reinterpret_cast<const char*>(NFS_AT(rdata_00899D8C)));
    if (::nfs::world::TimeOfDay::Current() == 1u)
        key = ::nfs::str::Hash(
            reinterpret_cast<const char*>(NFS_AT(rdata_00899D84)));
    SelectCurrent(key);
}

void* SunResources::ResolveAndPublishTexture(unsigned slot, unsigned key) {
    void* const texture = GetTextureInfo_503400(key, 1, 0);
    // The next texture callback must observe every preceding publication.
    FlareTextureCell(slot) = texture;
    return texture;
}

void* SunResources::LoadTrack() {
    SelectTrackSun();
    ResolveAndPublishTexture(0, 0x47beb4b6u);
    ResolveAndPublishTexture(1, 0xd4d26c59u);
    ResolveAndPublishTexture(2, 0x1744b82du);
    ResolveAndPublishTexture(3, 0xad3c5239u);
    return ResolveAndPublishTexture(4, 0xd4d80a65u);
}

unsigned SunResources::ClearTextures() {
    for (unsigned slot = 0; slot != FlareTextureCount; ++slot)
        FlareTextureCell(slot) = nullptr;
    return 0u;
}

// Native cdecl0 fronts preserve the final pointer/zero in EAX and bare return.
void* LoadSunTrack_503790() { return SunResources::LoadTrack(); }
unsigned SunTrackUnloader() { return SunResources::ClearTextures(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x00503790, nfs::render::LoadSunTrack_503790);
NFS_DIAGNOSTIC_CODE(0x00503790, nfs::render::LoadSunTrack_503790);
NFS_BIND_CODE(0x004fd490, nfs::render::SunTrackUnloader);
NFS_DIAGNOSTIC_CODE(0x004fd490, nfs::render::SunTrackUnloader);
