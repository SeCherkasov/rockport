#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void FEInterpNone(void* self, int key, void* out);
}  // namespace nfs::frontend



// One track's payload out of an object's table of 0x38-byte tracks, beside
// FEInterpNone (frontend/layoutgrid.cpp), which does the copying. Nothing
// in the image references it; placed by the callee.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005B5840, FEInterpNone: cdecl, three words (`add esp,0xc`).
using Interp5ba1c0Fn = void(void* track, int key, void* out);

}  // namespace

// 0x005BA1C0, 44 bytes. The track is entry `index` (a byte, `movzx`) of
// the table at +0x20, 0x38 bytes each; the payload lands in `out` at the
// word whose index is the track's signed byte +0x07 (`movsx`). Cdecl, four
// words, bare `ret`.
void CopyTrackPayload_5ba1c0(void* self, unsigned index, int key,
                             unsigned* out) {
    auto* const track = static_cast<unsigned char*>(At<void*>(self, 0x20)) +
                        (index & 0xffu) * 0x38u;
    ::nfs::Named<Interp5ba1c0Fn>(&::nfs::frontend::FEInterpNone)(
        track, key, out + static_cast<signed char>(track[7]));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ba1c0, nfs::frontend::CopyTrackPayload_5ba1c0);
NFS_DIAGNOSTIC_CODE(0x005ba1c0, nfs::frontend::CopyTrackPayload_5ba1c0);
