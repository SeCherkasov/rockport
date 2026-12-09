#include "game/render/device/occlusion_queries.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/render.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

SceneOcclusionProbe& SceneOcclusionProbe::Global() {
    static constinit SceneOcclusionProbe probe{};
    return probe;
}

OcclusionQueryState& OcclusionQueries::Global() {
    return SceneOcclusionProbe::Global().occlusion;
}

void OcclusionQueries::Initialize(OcclusionQueryState& state) {
    state.unk_00 = 0;
    state.unk_04 = 1;
    state.unk_08 = 0x3f000000u;
    state.unk_0c = 0x3f7ff972u;
    state.unk_10 = 0;
    state.unk_14 = 0;
    state.unk_18 = 0x3f800000u;
    state.unk_1c = 0;
    state.unk_20 = 0;

    for (unsigned index = 0; index < 4; ++index) {
        void* const device = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00982BDC));
        if (platform::render::CreateOcclusionQuery(device, const_cast<void**>(&state.queries[index])) != 0) {
            state.queries[index] = nullptr;
        }
    }
}

void OcclusionQueries::Release(OcclusionQueryState& state) {
    for (unsigned index = 0; index < 4; ++index) {
        void* const query = state.queries[index];
        if (query != nullptr) {
            platform::render::ReleaseObject(query);
            state.queries[index] = nullptr;
        }
    }
}

void NFS_THISCALL InitOcclusionQueries_6c00d0(OcclusionQueryState* state) {
    OcclusionQueries::Initialize(*state);
}

void NFS_THISCALL ReleaseOcclusionQueries_6c0130(OcclusionQueryState* state) {
    OcclusionQueries::Release(*state);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c00d0, nfs::render::InitOcclusionQueries_6c00d0);
NFS_DIAGNOSTIC_CODE(0x006c00d0, nfs::render::InitOcclusionQueries_6c00d0);
NFS_BIND_CODE(0x006c0130, nfs::render::ReleaseOcclusionQueries_6c0130);
NFS_DIAGNOSTIC_CODE(0x006c0130, nfs::render::ReleaseOcclusionQueries_6c0130);
