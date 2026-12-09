#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_constants.h"

#include <cstring>
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {
float* NormalisedCross_41ea60(const float* first, const float* second, float* out);
using NormalisedCross_41ea60Fn = float*(const float* first, const float* second, float* out);
void CrossProduct_444dc0(const float* a, const float* b, float* out);
void PublishUnitVector_40feb0(const float* source, float* destination);

namespace {
// Keep raw input words intact; no floating load is needed for these copies.
void CopyWord(void* to, const void* from) {
    std::memcpy(to, from, 4u);
}
}  // namespace

// All provider boundaries already publish their results into the row scratch.
// The forward vector is staged before any output matrix publication.
void Matrix4::BuildDirectionAxes(float* rows, const void* forward, const void* up) {
    float lift[4] = {0.0f, 1.0f, 0.0f, 0.0f};
    if (up != nullptr) {
        CopyWord(&lift[0], up);
        CopyWord(&lift[1], static_cast<const unsigned char*>(up) + 4);
        CopyWord(&lift[2], static_cast<const unsigned char*>(up) + 8);
    }
    CopyWord(&rows[8], forward);
    CopyWord(&rows[9], static_cast<const unsigned char*>(forward) + 4);
    CopyWord(&rows[10], static_cast<const unsigned char*>(forward) + 8);
    rows[11] = 0.0f;
    using NormalizeFn = void(const float* in, float* out);
    using CrossFn = void(const float* first, const float* second, float* out);
    // 0x0041EA60 answers in eax; the named seat drops it.
    ::nfs::Named<NormalizeFn>(&::nfs::math::PublishUnitVector_40feb0)(&rows[8], &rows[8]);
    ::nfs::Named<::nfs::math::NormalisedCross_41ea60Fn>(&::nfs::math::NormalisedCross_41ea60)(lift, &rows[8], &rows[0]);
    ::nfs::Named<CrossFn>(&::nfs::math::CrossProduct_444dc0)(&rows[8], &rows[0], &rows[4]);
}

// Original 0x006F1220: cdecl, three words, full output pointer, plain RET.
// Preserve native incoming four-byte stack alignment at the canonical entry.
__attribute__((force_align_arg_pointer))
void* Matrix4::BuildDirectionFrame(void* out, const void* forward, const void* up) {
    float rows[16];
    BuildDirectionAxes(rows, forward, up);
    const auto& origin = vectorConstants.identityQuaternion;
    CopyWord(&rows[12], &origin[0]);
    CopyWord(&rows[15], &origin[3]);
    CopyWord(&rows[13], &origin[1]);
    CopyWord(&rows[14], &origin[2]);
    rows[3] = 0.0f;
    rows[11] = 0.0f;
    rows[7] = 0.0f;
    ::nfs::CopyWords(out, rows, 16u);
    return out;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006f1220, nfs::math::Matrix4::BuildDirectionFrame);
NFS_DIAGNOSTIC_CODE(0x006f1220, nfs::math::Matrix4::BuildDirectionFrame);
