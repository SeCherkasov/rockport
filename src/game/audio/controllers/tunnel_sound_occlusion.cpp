#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/controllers/tunnel_sound_detail.h"
#include "core/field.h"
#include "core/opaque.h"
#include "game/world/collision/wcollisionmgr.h"
namespace nfs::sweep25 { long double DistanceXZY(const float*, const float*); }
namespace nfs::attrib { void Normalise4_4884a0(const float*, float*); }
namespace nfs::math { long double SquaredDistance_401930(const float*, const float*); }

namespace nfs::audio {
using namespace tunneldetail;
// 0x004be8e0: endpoint fourth words remain unwritten as in the native packet.
void TunnelSoundController::UpdateOcclusion(float elapsed) {

    if (Global<int>(NFS_AT(data_008EF998)) > 1) {
        return;
    }

    // One `fst`: the field takes the rounded word and the comparison runs on
    // the wide value the store left behind, so the two cannot be one variable.
    const long double remaining =
        static_cast<long double>(occlusionTimer) - elapsed;
    volatile float carried = static_cast<float>(remaining);
    StoreBits(occlusionTimer, static_cast<float>(carried));
    if (remaining > NFS_OBJ(sharedFloatZero)) {
        return;
    }

    StoreBits(occlusionTimer, NFS_OBJ(data_008EE764));

    const int mine = tunnelKind;
    const int current = static_cast<int>(NFS_OBJ(bss_00912120, .field_00));
    if (current == mine || (current != 3 && mine != 3)) {
        occluded = 0;
        return;
    }

    float ends[8];
    float* const segment = ::nfs::Opaque<float*>(ends);

    segment[0] = -NFS_OBJ(bss_00914560, [0].field_04);
    void* const body = At<void*>(base.owner, 0x34);
    ::nfs::StoreWord(segment, 0x8u, Global<unsigned>(NFS_AT(bss_00914560)));
    ::nfs::StoreWord(segment, 0x4u, Global<unsigned>(NFS_AT(bss_00914560, 0x8)));

    ::nfs::StoreWord(segment, 0x18u, At<unsigned>(body, 0x40));
    segment[4] = -At<float>(body, 0x44);
    ::nfs::StoreWord(segment, 0x14u, At<unsigned>(body, 0x48));

    // The reach is measured before the near end is lifted, and it is the
    // rounded word that is carried on -- the wide value only chooses whether
    // the far limit replaces it.
    const long double measured =
        ::nfs::sweep25::DistanceXZY(segment, segment + 4);
    volatile float narrowed = static_cast<float>(measured);
    float reach = narrowed;
    if (measured > NFS_OBJ(data_008EE768)) {
        reach = NFS_OBJ(data_008EE768);
    }

    volatile float lifted = static_cast<float>(
        static_cast<long double>(segment[1]) + NFS_OBJ(earlySharedFloatTwo));
    segment[1] = lifted;

    float heading[4];
    heading[0] = segment[0] - segment[4];
    heading[1] = segment[1] - segment[5];
    heading[2] = segment[2] - segment[6];
    heading[3] = segment[3] - segment[7];
    ::nfs::attrib::Normalise4_4884a0(heading, heading);

    unsigned char answer[0x58];
    ::nfs::world::Construct_4048c0(answer);

    // The normalised heading is the trace's own object, and its first two
    // words are taken back before the call: a zero and the integer three.
    ::nfs::StoreWord(heading, 0x0u, 0u);
    ::nfs::StoreWord(heading, 0x4u, 3u);
    if (::nfs::world::WCollisionMgr::CheckSegment(heading, segment, answer, 2) == 0) {
        occluded = 0;
        return;
    }

    // Both sides are squares: the reach comes back through the coprocessor
    // rounded and is multiplied by itself there.
    const long double reached = ::nfs::math::SquaredDistance_401930(
        segment, reinterpret_cast<const float*>(answer));
    const long double span =
        static_cast<long double>(reach) * reach - NFS_OBJ(earlySharedFloatNine);
    occluded = span > reached ? 1 : 0;
}

}  // namespace nfs::audio
