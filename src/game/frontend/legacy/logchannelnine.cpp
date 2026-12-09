#include "game/input/replay/session.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep23 {
}  // namespace nfs::sweep23



// LogChannelNine, zFe.obj.

namespace nfs::frontend {
// 0x00517F20, 57 bytes. Records or replays a nine-byte block through the
// joystick log: while replaying (0x0064C9B0) the block is read back
// (Joylog::GetData, 0x00660190, cdecl, channel 9), and while capturing
// (0x0064C9A0) it is written (Joylog::AddData, 0x00660230, cdecl, the
// same three words). Both checks run, in that order. stdcall, `ret 0x8`.
using Ask517f20Fn = unsigned ();
using Data517f20Fn = void(void* data, unsigned length, unsigned channel);

void NFS_STDCALL LogChannelNine_517f20(void* data, unsigned length) {
    if (::nfs::replay::PlaybackStateWord() != 0) {
        ::nfs::CodeAt<Data517f20Fn>(0x00660190u)(data, length, 9);
    }
    if (::nfs::replay::CaptureStateWord() != 0) {
        ::nfs::CodeAt<Data517f20Fn>(0x00660230u)(data, length, 9);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00517f20, nfs::frontend::LogChannelNine_517f20);
NFS_DIAGNOSTIC_CODE(0x00517f20, nfs::frontend::LogChannelNine_517f20);
