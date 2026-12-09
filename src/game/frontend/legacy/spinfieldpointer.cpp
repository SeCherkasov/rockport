#include "game/frontend/input/frontend_cursor.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
bool PointInBounds_54e760(float x, float y, void* object);;
using PointInBounds_54e760Fn = bool(float x, float y, void* object);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep31 {
void NFS_THISCALL StepDateField_574020(void* self, int delta);
}  // namespace nfs::sweep31



// 0x00588F60, 238 bytes, thiscall, bare `ret` -- `mov esi,ecx` at 0x00588F6A
// and nothing on the frame. Its one caller is 0x00593BA0.
//
// The pointer's two counters are read once, into two stack slots, and then
// asked about nine regions: three at +0x2C, +0x30 and +0x34, and six more at
// +0x58 through +0x6C. The counters are re-read out of those slots on every
// turn of the first loop, exactly as the original re-reads them.
//
// A hit among the first three moves the selection: the entry the index at
// +0x48 names is deselected under 0x7AB5521A, the index becomes the one that
// was hit, and the new entry is selected under 0x249DB7B7. Both keys carry a
// clear byte of 1.
//
// A hit among the six arrows does the same to the index -- but the index there
// is the arrow's number HALVED (`cdq; sub; sar 1` at 0x00588FF5, a signed
// divide by two), so the six arrows belong to the three fields in pairs, and
// the selection only moves when that half differs from where the index already
// is. Then the field is stepped: the odd arrow of each pair by -1 and the even
// one by +1.
//
// Missing everything in the second loop returns without touching anything.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00515960: the pointer's two counters, each less its bias. cdecl over two
// words, bare `ret`. FrontendCursor::ReadPosition retains that packet.

// 0x0054E760: is the point inside the region. cdecl over three words, bare
// `ret`, the answer in al. Replaced by nfs::frontend::PointInBounds_54e760,
// hence CodeAt.
using InsideFn = bool (float x, float y, void* object);

// 0x0054E890: a region against the pointer, gated on 0x00987F71. cdecl over
// one word, bare `ret`. Replaced by nfs::frontend::CheckCounters<1>,
// hence CodeAt.
using HitFn = unsigned char(unsigned region);

// 0x00574020: the field stepped by one, either way. thiscall, `ret 0x4`.
// Replaced by nfs::sweep31::StepDateField_574020, hence CodeAt.
using StepFn = void NFS_THISCALL(void* self, int delta);

constexpr unsigned kDeselect = 0x7ab5521au;
constexpr unsigned kSelect = 0x249db7b7u;

void MoveSelection(void* self, int to) {
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(At<void*>(self, 0x2c + static_cast<unsigned>(At<int>(self, 0x48)) * 4u)), kDeselect, 1);
    At<int>(self, 0x48) = to;
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(At<void*>(self, 0x2c + static_cast<unsigned>(to) * 4u)), kSelect, 1);
}

}  // namespace

void NFS_THISCALL PickSpinFieldUnderPointer_588f60(void* self) {
    float first = 0.0f;
    float second = 0.0f;
    ::nfs::frontend::FrontendCursor::ReadPosition(&first, &second);

    for (int slot = 0; slot < 3; ++slot) {
        if (::nfs::Named<::nfs::frontend::PointInBounds_54e760Fn>(&::nfs::frontend::PointInBounds_54e760)(
                first, second,
                At<void*>(self, 0x2c + static_cast<unsigned>(slot) * 4u)) != 0) {
            MoveSelection(self, slot);
            break;
        }
    }

    for (int arrow = 0; arrow < 6; ++arrow) {
        if (::nfs::CodeAt<HitFn>(0x0054e890u)(
                At<unsigned>(self, 0x58 + static_cast<unsigned>(arrow) * 4u)) ==
            0) {
            continue;
        }

        const int slot = arrow / 2;
        if (At<int>(self, 0x48) != slot) {
            MoveSelection(self, slot);
        }
        ::nfs::Named<StepFn>(&::nfs::sweep31::StepDateField_574020)(self, (arrow & 1) != 0 ? -1 : 1);
        return;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00588f60, nfs::frontend::PickSpinFieldUnderPointer_588f60);
NFS_DIAGNOSTIC_CODE(0x00588f60, nfs::frontend::PickSpinFieldUnderPointer_588f60);
