#include "game/math/calculation.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"

namespace nfs::math {
void* eCreateRotationZ(float* result, unsigned angle);;
using eCreateRotationZFn = void*(float* result, unsigned angle);;
void* eMulVector(void* result, const void* matrix, const void* vector);;
using eMulVectorFn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// The axis pair of a billboard, built from a selector and a packed angle.
//
// One function, 0x004FDFE0, and its whole body is a six-way switch on a
// selector three above zero. Five of the six answers are the same shape: two
// four-vectors, filled with the two axes of a coordinate plane and then turned
// inside that plane by a sixteen-bit angle. The sixth (selector 8) takes the
// pair out of the first two columns of a caller's matrix and turns it by the
// same angle through the D3DX transform the game keeps at 0x006BD920.
//
// Selectors 4 and 7 are holes in the table -- they share the out-of-range
// branch -- and both answer false without touching either output. Selector 8
// answers false as well when no matrix was handed in; that guard is the only
// null guard in the body, and it is placed exactly where the original places
// it, at 0x004FE176, before the first read of the matrix.
//
// The sine and the cosine go BY NAME: 0x0045DB30 and 0x0045DBF0 are both
// replaced already, and an OriginalAt onto a replaced address comes back to
// us. The rotation builder at 0x006BDB50 and the transform thunk at
// 0x006BD920 are reached by address (CodeAt), as the original reaches them;
// both are ours in math/emulvector.cpp.
//
// One thing about that thunk is worth stating rather than hiding: behind it
// is D3DXVec3Transform, which writes a D3DXVECTOR4 -- sixteen bytes, with
// 1.0f in the fourth. The original clears the fourth component of both
// outputs at 0x004FE186 and 0x004FE1A1 and then lets the transform put the
// one back over it, so on the selector-8 path with a non-zero angle the
// answer really does carry a one there. Both outputs are four floats wide on
// every path, which is what makes that safe.

namespace nfs::math {

// Both live at replaced addresses; see the note above.
Calculation SineOfPackedAngle(unsigned short angle);

namespace {

// 0x006BDB50. Writes a sixteen-float rotation about the third axis into the
// destination: cosine at 0x00 and 0x14, sine at 0x04, minus the sine at 0x10,
// ones at 0x28 and 0x3C, zeroes everywhere else. Bare `ret`, so cdecl, and
// the destination is the first of its two stack arguments.
using MakeSpinMatrixFn = void* (float*, unsigned);

// 0x006BD920. Twenty-one bytes that reorder three stack words and tail into
// the D3DX import at 0x007E7D64: it reads (destination, matrix, source) and
// hands the import (destination, source, matrix). Bare `ret` after a stdcall
// callee, so cdecl with three arguments.
using TransformByMatrixFn = void* (float*, const float*, const float*);

}  // namespace

// 0x004FDFE0. Fill two four-vectors with the axis pair named by `selector`,
// turned by `angle` inside their own plane. Answers false for a selector the
// table does not name and for selector 8 without a matrix; true otherwise,
// including when the angle is zero and the untuned pair stands.
//
// The frame is aligned (`and esp,0xfffffff0`) and the flag lives in a byte of
// it, initialised to one at 0x004FDFF5 and cleared only on the two refusing
// paths. Every path reads it back into al on the way out, which is why the
// answer is `bool`.
//
// The cosine is rounded through a slot on each of the three in-plane paths --
// the original writes it to the frame with `fstp DWORD PTR [esp+0x20]` and
// reads the four bytes back as an integer word to place it -- so the value
// that lands in both outputs is the narrowed one. The sine is not: the
// original keeps it on the register stack across `fst`, negates it there with
// `fchs` and stores the negation straight out, and since both destinations are
// four bytes the two widths cannot be told apart.
bool BuildAxisPairForSelector(int selector, float* first, float* second,
                              const unsigned short* angleSource,
                              const float* matrix) {
    const unsigned choice = static_cast<unsigned>(selector) - 3u;
    if (choice > 5u) {
        // 0x004FDFFA: out of the table's range, and no output is touched.
        return false;
    }

    switch (choice) {
        case 0: {
            // Selector 3, entry 0x004FE0F7. The plane of the second and third
            // axes: first = (0, cos, sin, 0), second = (0, -sin, cos, 0).
            first[0] = 0.0f;
            first[1] = 1.0f;
            first[2] = 0.0f;
            first[3] = 0.0f;
            second[0] = 0.0f;
            second[1] = 0.0f;
            second[2] = 1.0f;
            second[3] = 0.0f;

            const unsigned short angle = *angleSource;
            if (angle == 0) {
                return true;
            }

            volatile float cosineSlot = CosineOfPackedAngle(angle);
            const float cosine = cosineSlot;
            const Calculation sine = SineOfPackedAngle(*angleSource);

            first[2] = sine;   // 0x004FE143, `fst` -- the value stays on the
                               // register stack for the negation below.
            second[1] = -sine; // 0x004FE158
            first[0] = 0.0f;
            first[1] = cosine;
            first[3] = 0.0f;
            second[0] = 0.0f;
            second[2] = cosine;
            second[3] = 0.0f;
            return true;
        }
        case 2: {
            // Selector 5, entry 0x004FE07D. The plane of the first and third
            // axes: first = (cos, 0, -sin, 0), second = (sin, 0, cos, 0).
            first[0] = 1.0f;
            first[1] = 0.0f;
            first[2] = 0.0f;
            first[3] = 0.0f;
            second[0] = 0.0f;
            second[1] = 0.0f;
            second[2] = 1.0f;
            second[3] = 0.0f;

            const unsigned short angle = *angleSource;
            if (angle == 0) {
                return true;
            }

            volatile float cosineSlot = CosineOfPackedAngle(angle);
            const float cosine = cosineSlot;
            const Calculation sine = SineOfPackedAngle(*angleSource);

            // 0x004FE0C9 duplicates the sine before negating it, so the
            // negated copy goes out first and the plain one after.
            first[2] = -sine;  // 0x004FE0D1
            second[0] = sine;  // 0x004FE0DC
            first[0] = cosine;
            first[1] = 0.0f;
            first[3] = 0.0f;
            second[2] = cosine;
            second[1] = 0.0f;
            second[3] = 0.0f;
            return true;
        }
        case 3: {
            // Selector 6, entry 0x004FE007. The plane of the first and second
            // axes: first = (cos, sin, 0, 0), second = (-sin, cos, 0, 0).
            first[0] = 1.0f;
            first[1] = 0.0f;
            first[2] = 0.0f;
            first[3] = 0.0f;
            second[0] = 0.0f;
            second[1] = 1.0f;
            second[2] = 0.0f;
            second[3] = 0.0f;

            const unsigned short angle = *angleSource;
            if (angle == 0) {
                return true;
            }

            volatile float cosineSlot = CosineOfPackedAngle(angle);
            const float cosine = cosineSlot;
            const Calculation sine = SineOfPackedAngle(*angleSource);

            first[1] = sine;    // 0x004FE051, `fst`
            second[0] = -sine;  // 0x004FE062
            first[0] = cosine;
            first[2] = 0.0f;
            first[3] = 0.0f;
            second[1] = cosine;
            second[2] = 0.0f;
            second[3] = 0.0f;
            return true;
        }
        case 5: {
            // Selector 8, entry 0x004FE16F. The pair is the first two columns
            // of the caller's four-by-four, and the turn is done by the same
            // matrix transform the rest of the game uses.
            if (matrix == nullptr) {
                // 0x004FE176. The guard stands before the first read of the
                // matrix and clears the flag.
                return false;
            }

            // 0x004FE178..0x004FE1A9. The order is the original's and it
            // matters: all three of the first column are on the register
            // stack before any of them is stored, so `first` may lie over
            // the column it is read from; but the second column is read
            // AFTER the first has been written, so a `second` overlapping
            // the matrix sees whatever the first store left there. Reading
            // all six up front would be the safer code and the wrong one.
            const volatile Calculation firstColumnX = matrix[0];
            const volatile Calculation firstColumnY = matrix[4];
            const volatile Calculation firstColumnZ = matrix[8];

            first[3] = 0.0f;  // 0x004FE186, before the three stores
            first[0] = firstColumnX;
            first[1] = firstColumnY;
            first[2] = firstColumnZ;

            const volatile Calculation secondColumnX = matrix[1];
            const volatile Calculation secondColumnY = matrix[5];
            const volatile Calculation secondColumnZ = matrix[9];

            second[3] = 0.0f;  // 0x004FE1A1
            second[0] = secondColumnX;
            second[1] = secondColumnY;
            second[2] = secondColumnZ;

            const unsigned short angle = *angleSource;
            if (angle == 0) {
                return true;
            }

            float spin[16];
            ::nfs::Named<::nfs::math::eCreateRotationZFn>(&::nfs::math::eCreateRotationZ)(spin, angle);
            ::nfs::Named<::nfs::math::eMulVectorFn>(&::nfs::math::eMulVector)(first, spin,
                                                               first);
            ::nfs::Named<::nfs::math::eMulVectorFn>(&::nfs::math::eMulVector)(second, spin,
                                                                second);
            return true;
        }
        default:
            // Entries 1 and 4 of the table -- selectors 4 and 7 -- share the
            // out-of-range branch at 0x004FE1F2.
            return false;
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004fdfe0, nfs::math::BuildAxisPairForSelector);
NFS_DIAGNOSTIC_CODE(0x004fdfe0, nfs::math::BuildAxisPairForSelector);
