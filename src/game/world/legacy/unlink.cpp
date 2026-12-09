#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/online/onlineracer.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/world/render/view_listener_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::b16 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b16


namespace nfs::world {

// =========================================================== unknown ====

using nfs::b16::At;
using nfs::b16::Bytes;
using nfs::b16::Global;


// 0x00734FE0. Five states answer yes outright; for anything else the answer
// depends on the counter at 0x009B0FA0 and on the state being below two. Both
// comparisons are signed in the original and stay signed here.
unsigned char NFS_THISCALL StateAllows_734fe0(void* self) {
    const int state = static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1144;
    if (state == 4 || state == 6 || state == 0 || state == 5 || state == 3) {
        return 1u;
    }
    if (static_cast<int>(NFS_OBJ(onlineManagerStorage, .field_00)) < 6) {
        return 0u;
    }
    if (state >= 2) {
        return 0u;
    }
    return 1u;
}

// 0x007696B0. One float into +8 of the object behind 0x009B392C.
void StoreScalar_7696b0(float value) {
    At<float>(::nfs::render::CurrentSkyLightingState(), 8) = value;
}

// 0x00744D40. The first entry of the pointer array at 0x009B37CC (0x009B37D4
// holds its length) whose +0x30 is the key.
void* FindByField30_744d40(void* key) {
    const auto& listeners = ::nfs::world::RenderViewListeners();
    void** const first = listeners.Entries();
    void** const last = first + listeners.Count();
    for (void** it = first; it != last; ++it) {
        void* const item = *it;
        if (At<void*>(item, 0x30) == key) {
            return item;
        }
    }
    return nullptr;
}

// 0x00722840. The same search over the 0x120-byte records at 0x009A3A14, whose
// count is at 0x009A3A18; the key is the SIGNED word at +0x8A.
void* FindByCode_722840(int code) {
    const int count = Global<int>(NFS_AT(bss_009A3A18));
    if (count <= 0) {
        return nullptr;
    }
    char* record = Global<char*>(NFS_AT(bss_009A3A14));
    for (int index = 0; index < count; ++index, record += 0x120) {
        if (At<short>(record, 0x8a) != code) {
            continue;
        }
        return record;
    }
    return nullptr;
}


}  // namespace nfs::world

NFS_BIND_CODE(0x00734fe0, nfs::world::StateAllows_734fe0);
NFS_DIAGNOSTIC_CODE(0x00734fe0, nfs::world::StateAllows_734fe0);
NFS_BIND_CODE(0x007696b0, nfs::world::StoreScalar_7696b0);
NFS_DIAGNOSTIC_CODE(0x007696b0, nfs::world::StoreScalar_7696b0);
NFS_BIND_CODE(0x00744d40, nfs::world::FindByField30_744d40);
NFS_DIAGNOSTIC_CODE(0x00744d40, nfs::world::FindByField30_744d40);
NFS_BIND_CODE(0x00722840, nfs::world::FindByCode_722840);
NFS_DIAGNOSTIC_CODE(0x00722840, nfs::world::FindByCode_722840);
