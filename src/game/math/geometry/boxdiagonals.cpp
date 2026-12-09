#include "game/math/geometry/geometry_kernels.h"
#include "core/hook.h"
#include "game/math/vectors/vector_constants.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool NFS_THISCALL ProbeNearerRecord_77a8b0(void* self, void* groups, void* query, void* segment, void* result);
void RotatePoint(const float* point, const void* matrix, float* result);
}  // namespace nfs::math
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world



// The four diagonals of a box pushed against whatever the world puts in their
// way, one after the other, with the displacement carrying forward.
//
// The frame: `sub esp,0x134` then four pushes, so esp = E-0x144 for the body
// and the four words at [esp+0x148], [esp+0x14C], [esp+0x150] and [esp+0x154]
// are E+0x4 .. E+0x10 -- the four the `ret 0x10` at 0x0077AE0C takes off. The
// object arrives in ecx and is parked at E-0xEC (0x0077AA43) until the probe
// wants it.
//
// Three refusals stand before anything is built (0x0077AA3D, 0x0077AA55,
// 0x0077AA67): no container, no first element, or no elements between its
// +0x04 and +0x08. All three answer no.
//
// Then the eight corners. The table at 0x008B5CD0 holds eight sign triples --
// four antipodal pairs -- and each one scales the half-extents at +0x90,
// +0x94 and +0x98, goes through the rotation at the box's +0x10
// (nfs::math::RotatePoint) and lands about the centre at +0x00. The corners
// live at E-0x80 and up, sixteen bytes apart, with 1.0f in the fourth word.
// The original writes 2.0f into that word first (0x0077AB66) and overwrites it
// at 0x0077AB99 within the same turn, so only the 1.0f is kept here.
//
// Then four turns, one per antipodal pair. The pair, shifted by the running
// displacement, is handed to ProbeNearerRecord_77a8b0 as a segment; a turn
// that finds nothing goes on to the next. A turn that finds something with no
// responder to tell answers yes at once (0x0077AC64).
//
// Otherwise the end nearer the contact point is picked -- `fcompp` with
// `test ah,0x41` and `jne` at 0x0077ACCE, so only a strictly farther far end
// keeps the near one and an unordered pair goes with the far one -- and the
// contact normal is turned to face it. `test ah,0x5` with `jp` at 0x0077AD5B
// tests the negated dot, so the normal is flipped exactly when the dot came
// out above nought, and the depth that goes to the responder and into the
// record's +0x1C is the same wide value put away narrow twice (`fst` at
// 0x0077AD8F, `fstp` at 0x0077AD94).
//
// The responder is asked through the first slot of its own vtable -- `mov
// eax,[ebp+0x0]` then `call DWORD PTR [eax]`, so the table is reached through
// the object and the object rides in ecx -- and when it says yes the normal
// scaled by the depth is added to the displacement, which the next diagonal
// starts from. The turn counts either way (0x0077ADEC).

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// 0x004048C0 -- thiscall, no stack words, bare `ret`. Ours
// (nfs::world::Construct_4048c0), hence CodeAt.
using ConstructFn = void* NFS_THISCALL(void* self);

// 0x00466520 -- cdecl, three stack words, bare `ret`. Ours
// (nfs::math::RotatePoint), hence CodeAt. It carries the fourth word of the
// point across into the fourth word of the result.
using RotateFn = void(const float* point, const void* matrix, float* result);

// 0x0077A8B0 -- thiscall, four stack words, `ret 0x10`. Ours
// (nfs::math::ProbeNearerRecord_77a8b0), hence CodeAt.
using ProbeFn = bool NFS_THISCALL(void* self, void* groups, void* query,
                                  void* segment, void* result);

// The first slot of the responder's own vtable. Three stack words and the
// object in ecx; nothing cleans the stack at the call site, so the slot's
// `ret` takes 0xC.
using RespondFn = unsigned char NFS_THISCALL(void* self, void* record,
                                             float* point, void* extra);

// The eight sign triples, sixteen bytes apart.
constexpr auto kSigns = NFS_DATA_LOCATION(rdata_008B5CD0);

}  // namespace

// 0x0077AA30, 1006 bytes. thiscall, `ret 0x10` at 0x0077AE0C and 0x0077AE1B.
bool NFS_THISCALL WCollisionMgr_Collide(void* self, void* box, void* groups,
                                           void* responder, void* extra) {
    ::nfs::NoteCollidePath(::nfs::kPathInstance);
    if (groups == nullptr) {
        return false;
    }
    unsigned char* const first = At<unsigned char*>(groups, 0x4);
    if (first == nullptr) {
        return false;
    }
    if ((static_cast<int>(At<unsigned char*>(groups, 0x8) - first) >> 2) == 0) {
        return false;
    }

    const float* const signs = ::nfs::OpaqueAt<const float>(NFS_LOCATION_ADDRESS(kSigns));
    float corners[8][4];
    geometry::BuildBoxCorners(&At<float>(box,0),&At<float>(box,0x90),Bytes(box,0x10),signs,&corners[0][0]);

    // 0x0077ABB6: the zero vector in .rdata. Its fourth word is copied too
    // and read by nobody, so it is left out.
    float offset[3]={std::bit_cast<float>(::nfs::math::vectorConstants.identityQuaternion[0]),
                     std::bit_cast<float>(::nfs::math::vectorConstants.identityQuaternion[1]),
                     std::bit_cast<float>(::nfs::math::vectorConstants.identityQuaternion[2])};

    // 0x0077AA47: nought until a diagonal comes back with a contact.
    bool answered = false;

    for (int diagonal = 0; diagonal < 4; ++diagonal) {
        const float* const nearSign = corners[diagonal * 2];
        const float* const farSign = corners[diagonal * 2 + 1];

        // The two ends, sixteen bytes apart, as the probe wants them. The
        // fourth word of each is the frame's leftovers in the original and is
        // never read back.
        float ends[8];
        geometry::OffsetDiagonal(nearSign,farSign,offset,ends);

        unsigned char record[0x58];
        ::nfs::Named<ConstructFn>(&::nfs::world::Construct_4048c0)(record);

        if (!::nfs::Named<ProbeFn>(&::nfs::math::ProbeNearerRecord_77a8b0)(self, groups, nullptr, ends,
                                                 record)) {
            continue;
        }
        if (responder == nullptr) {
            return true;
        }

        float chosen[4];
        const float depth=geometry::ResolveDiagonalContact(ends,
            &At<float>(record,0x00),&At<float>(record,0x10),chosen);
        At<float>(record, 0x1c) = depth;

        void* const* const table =
            *reinterpret_cast<void* const* const*>(responder);
        RespondFn* const respond = reinterpret_cast<RespondFn*>(table[0]);
        const unsigned char accepted = respond(responder, record, chosen,
                                               extra);

        // Off unless nfsmw_decomp.cfg said `collide`, and then it writes down
        // the contact the collider has just taken. Read after the responder
        // ran, which is the state the responder saw -- normal already turned.
        if (::nfs::CollideWatchOn()) {
            ::nfs::ReportContact(&At<float>(record, 0x00),
                                 &At<float>(record, 0x10), depth, record,
                                 responder, accepted);
        }

        if (accepted != 0) {
            geometry::AccumulateContactOffset(offset,&At<float>(record,0x10),At<float>(record,0x1c));
        }
        answered = true;
    }

    return answered;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0077aa30, nfs::math::WCollisionMgr_Collide);
NFS_DIAGNOSTIC_CODE(0x0077aa30, nfs::math::WCollisionMgr_Collide);
