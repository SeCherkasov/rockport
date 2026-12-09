#include "core/original_data/shared/camera_support_tables.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The sound library's angle units (unassigned_19/20.obj, next to the pan
// tables at 0x0081FB87): a 16-bit angle turned into degrees by the float
// at 0x00894958, 0.0054931640625 = 360/65536.

namespace nfs::audio {

// 0x0081FB23, 21 bytes. Cdecl, one word, of which only the low half is
// read (`movzx eax, WORD PTR [ebp+0x8]`). The product is left on the
// register stack at full width (`fild`, `fmul`, `ret`), so the answer is
// long double.
long double AngleDegrees_81fb23(unsigned angle) {
    const int whole = static_cast<unsigned short>(angle);
    return static_cast<long double>(whole) *
           *reinterpret_cast<const float*>(NFS_AT(packedAngleDegreesPerUnit));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081fb23, nfs::audio::AngleDegrees_81fb23);
NFS_DIAGNOSTIC_CODE(0x0081fb23, nfs::audio::AngleDegrees_81fb23);
