#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/player_camera_frame.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/camera/controllers/ice_manager.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

#include <cstdint>
#include <limits>

namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
}  // namespace nfs::camera
namespace nfs::math {
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::stl {
}  // namespace nfs::stl



// Batch 16, part A.
//
// One body, and it is here on its own because it is the one the previous batch
// put down: 0x0047EF70, 925 bytes, the largest thing in the round. It was left
// alone on the belief that its first call -- 0x0047EED0, which takes its
// receiver in esi and never writes it -- had no mirror in `src/core/preserve.h`.
// It does: NFS_PASS_ESI_CDECL_R, and the shape it needs is the zero-stack-argument
// one, where the register argument is the only argument there is.

namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0045D380 -- step `count` links along the circular list whose head is the
// receiver, and answer the head itself when the walk wraps. thiscall, one stack
// argument, `ret 0x4`.
using ListStepFn = void* NFS_THISCALL(void* head, int count);

// 0x0047B300 -- thiscall on the singleton at 0x008EE320, one stack argument
// (the address of a three-float vector it adjusts in place), `ret 0x4`. The
// answer is ignored at every site.
using AdjustVectorFn = void NFS_THISCALL(void* self, float* vector);

// 0x006BD940 -- the game's wrapper around D3DXVec3Transform. It swaps its
// second and third arguments before forwarding
// (`mov eax,[esp+8]; mov ecx,[esp+0xc]; mov edx,[esp+4]; push eax; push ecx;
// push edx; jmp-through`), so the order here is (out, matrix, in) and the one
// underneath gets (out, in, matrix). It never removes the twelve bytes it
// pushed because the import behind it is __stdcall.
//
// The destination is a D3DXVECTOR4: sixteen bytes, `1.0f` fourth. That is why
// every vector this body hands it is four floats wide and not three.
using TransformFn = void* (float* out, const float* matrix, const float* in);

// 0x0045F490 -- normalise a three-float vector. cdecl, (out, in), `ret`. It is
// safe to call in place, and this body does: the length is taken from all three
// components and the z component stashed on the stack before the first store.
using NormalizeFn = void(float* out, const float* in);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0047EF70 -- over the entry whose key matches, pick the link whose plane
// normal points most nearly along the first row of the view matrix, and answer
// its index.
//
// thiscall on the singleton at 0x008EE320, two stack arguments, `ret 0x8`. The
// one caller (0x006F51F0, at 0x006F54AC) hands it the hash of a name and a
// pointer to a matrix it built one instruction earlier, and stores the answer:
// `mov DWORD PTR [ebp+0x10],eax`. So the answer is part of the contract.
//
// The receiver's layout, as this body reads it:
//
//     +0x00   entries, an array of 0x14-byte records
//     +0x14   how many of them there are
//
// and a record:
//
//     +0x00   key
//     +0x08   how many links hang off it
//     +0x0C   head of the circular list of links
//
// A link is stepped to with 0x0045D380 and its payload begins at +0x28, behind
// a two-byte count at +0x14. The original reads that count off the pointer it
// has just forced to null when the walk wrapped -- `cmp eax,esi; jne; xor eax,eax`
// and then `mov cx,WORD PTR [eax+0x14]` -- and then converts it to the payload
// with a test that cannot fail once the count is positive:
//
//     dec ecx; jns take; test ecx,ecx; jne drop; take: eax += 0x28
//
// `dec` of a positive number is never negative, so `jns` is always taken.
// The wrapped sentinel is now skipped before reading the count; real links
// retain the original positive-count test and payload selection.
//
// The payload picks a side from its own byte at +0x01 and then reads two
// records that are indexed by that side twice over, once at stride 0x84 and
// once at stride 0x0C:
//
//     rec  = payload + 0x84*side
//     a    = rec + 0x0C*side + 0x1C   (three floats)
//     b    = rec + 0x0C*side + 0x34   (three floats)
//     kind of a = rec[0x04], kind of b = rec[0x05]
//
// The two strides are genuinely different -- the kind bytes are at the 0x84
// one and the vectors at 0x84+0x0C -- so this is a pair of sub-records each
// holding a pair of points, and the side selects the same half of both.
//
// Each of the two vectors is then put into world space the same way, and the
// kind byte says how:
//
//     3   ask the singleton at 0x008EE320 to adjust it, then transform it by
//         the caller's matrix
//     0   transform it by the view matrix this body built
//     2   add the view matrix's translation row and nothing else
//     otherwise leave it alone
//
// with the y component negated first whenever the byte at 0x009110A0 is set.
// Note that the adjustment for kind 3 happens before the switch, not inside it.
//
// The score is the difference of the two transformed points, flattened to the
// xy plane (z is zeroed, not computed), normalised, and dotted with the first
// row of the view matrix -- z included, so the third term is a multiply by the
// zero that was just stored. `fcom` plus `test ah,0x41` plus `jne` keeps the
// link only when the dot is strictly greater, which is what `>` gives for NaN
// as well.
//
// The best index is one variable, not two. The original keeps it at [esp+0x48]
// and copies it into esi after each matched record; esi is what the `ret`
// answers, and the only path that returns without going through that copy --
// a matched record with fewer than two links -- leaves esi holding what the
// previous copy put there. The two are therefore equal wherever either is read.
// The best score, by contrast, is reset to -1.0f for every matched record.
// ---------------------------------------------------------------------------
int NFS_THISCALL PickBestAlignedLink_47ef70(void* self, unsigned key,
                                           const float* caller_matrix) {
    auto* const obj = static_cast<::nfs::camera::ICEManager*>(self);
    float view[16];
    // 0x0047EED0 writes all sixteen words before its first branch, so the
    // sixteen `mov DWORD PTR [esp+..],0x0` the original spends here cannot be
    // observed. Reproducing them as a fill is what -O3 turns into a memset.
    reinterpret_cast<::nfs::camera::PlayerCameraFrame*>(view)->CapturePlayer();

    int best_index = 0;
    // 0x0047F2EB reloads the group count after the descendant calls.
    for (int i = 0; i < obj->field_14; ++i) {
        unsigned char* const groups = static_cast<unsigned char*>(obj->field_0);
        const auto base = reinterpret_cast<std::uintptr_t>(groups);
        const unsigned count = static_cast<unsigned>(obj->field_14);
        if (groups == nullptr ||
            count > (std::numeric_limits<std::uintptr_t>::max() - base) / 0x14u) {
            return best_index;
        }
        unsigned char* record = groups + 0x14u * static_cast<unsigned>(i);
        if (At<unsigned>(record, 0x00) != key) {
            continue;
        }
        const int links = At<int>(record, 0x08);
        if (links < 2) {
            return best_index;
        }
        void* head = record + 0x0c;
        float best = -1.0f;
        for (int j = 0; j < links; ++j) {
            unsigned char* link = static_cast<unsigned char*>(
                ::nfs::CodeAt<ListStepFn>(0x0045d380u)(head, j));
            if (link == static_cast<unsigned char*>(head)) {
                link = nullptr;
            }
            if (link == nullptr) {
                continue;
            }
            __asm__("" : "+r"(link));
            const short held = At<short>(link, 0x14);
            if (held <= 0) {
                continue;
            }
            unsigned char* payload = link + 0x28;
            __asm__("" : "+r"(payload));

            const unsigned side = At<unsigned char>(payload, 0x01) != 0 ? 1u : 0u;
            unsigned char* rec = payload + 0x84 * side;
            const unsigned slot = 0x0c * side;

            const bool flip = ::nfs::camera::CurrentCameraTrackDisplayState().directionFlip != 0;

            float a[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            a[0] = At<float>(rec, slot + 0x1c);
            a[1] = At<float>(rec, slot + 0x20);
            a[2] = At<float>(rec, slot + 0x24);
            if (flip) {
                a[1] = -a[1];
            }
            const unsigned char kind_a = At<unsigned char>(rec, 0x04);
            if (kind_a == 3) {
                ::nfs::Named<AdjustVectorFn>(&::nfs::camera::SampleView_47b300)(
                    reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), a);
                // The sample's scene callbacks may replace the group block.
                // Do not read the old payload or walk its old head afterwards.
                if (obj->field_0 != groups || obj->field_14 <= i) {
                    break;
                }
            }
            if (kind_a == 0) {
                ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(a, view, a);
            } else if (kind_a == 2) {
                a[0] += view[12];
                a[1] += view[13];
                a[2] += view[14];
            } else if (kind_a == 3) {
                ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(a, caller_matrix, a);
            }

            const bool flip_b = ::nfs::camera::CurrentCameraTrackDisplayState().directionFlip != 0;

            float b[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            b[0] = At<float>(rec, slot + 0x34);
            b[1] = At<float>(rec, slot + 0x38);
            b[2] = At<float>(rec, slot + 0x3c);
            if (flip_b) {
                b[1] = -b[1];
            }
            const unsigned char kind_b = At<unsigned char>(rec, 0x05);
            if (kind_b == 3) {
                ::nfs::Named<AdjustVectorFn>(&::nfs::camera::SampleView_47b300)(
                    reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), b);
                if (obj->field_0 != groups || obj->field_14 <= i) {
                    break;
                }
            }
            if (kind_b == 0) {
                ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(b, view, b);
            } else if (kind_b == 2) {
                b[0] += view[12];
                b[1] += view[13];
                b[2] += view[14];
            } else if (kind_b == 3) {
                ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(b, caller_matrix, b);
            }

            float delta[4];
            delta[0] = a[0] - b[0];
            delta[1] = a[1] - b[1];
            delta[2] = 0.0f;
            delta[3] = 0.0f;
            ::nfs::Named<NormalizeFn>(&::nfs::math::NormaliseThree)(delta, delta);

            const float dot =
                (delta[0] * view[0] + delta[1] * view[1]) + view[2] * delta[2];
            if (dot > best) {
                best = dot;
                best_index = j;
            }
        }
    }
    return best_index;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0047ef70, nfs::math::PickBestAlignedLink_47ef70);
NFS_DIAGNOSTIC_CODE(0x0047ef70, nfs::math::PickBestAlignedLink_47ef70);
