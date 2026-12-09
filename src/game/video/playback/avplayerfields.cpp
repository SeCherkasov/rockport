#include "core/hook.h"
#include "core/original.h"

// One-field setters of the AV player's run in `.text` (0x007F7654 up to
// the codecs, see video/edsubtitletable.cpp for why that run is the movie
// player). None of them has a caller or a reference left in the image;
// they are placed by that run. The ones at 0x007F8847..0x007F88E2 are the
// setters of the 0x34-byte overlay record (video/edsubtitletable.cpp),
// whose other dword setters 0x007F8853..0x007F88A1 are already replaced
// (dead/backby.cpp, SetField).

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F781D (+0x00), 0x007F7855 (+0x00), 0x007F7BAD (+0x70), 0x007F8847
// (+0x00) and 0x007F88AE (+0x20), 12 or 13 bytes each: the stack word
// stored at the offset; eax leaves holding it. Thiscall, `ret 0x4`.
template <unsigned Offset>
unsigned NFS_THISCALL SetWord_7f781d(void* self, unsigned value) {
    At<unsigned>(self, Offset) = value;
    return value;
}

// 0x007F88BB (+0x24), 0x007F88C8 (+0x25), 0x007F88D5 (+0x26) and
// 0x007F88E2 (+0x27), 13 bytes each: the low byte of the stack word
// stored at the offset (the A, R, G, B bytes of the overlay record); only
// al is written, so nothing is answered. Thiscall, `ret 0x4`.
template <unsigned Offset>
void NFS_THISCALL SetByte_7f88bb(void* self, unsigned char value) {
    At<unsigned char>(self, Offset) = value;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f781d, nfs::video::SetWord_7f781d<0x0u>);
NFS_DIAGNOSTIC_CODE(0x007f781d, nfs::video::SetWord_7f781d<0x0u>);
NFS_BIND_CODE(0x007f7855, nfs::video::SetWord_7f781d<0x0u>);
NFS_DIAGNOSTIC_CODE(0x007f7855, nfs::video::SetWord_7f781d<0x0u>);
NFS_BIND_CODE(0x007f7bad, nfs::video::SetWord_7f781d<0x70u>);
NFS_DIAGNOSTIC_CODE(0x007f7bad, nfs::video::SetWord_7f781d<0x70u>);
NFS_BIND_CODE(0x007f8847, nfs::video::SetWord_7f781d<0x0u>);
NFS_DIAGNOSTIC_CODE(0x007f8847, nfs::video::SetWord_7f781d<0x0u>);
NFS_BIND_CODE(0x007f88ae, nfs::video::SetWord_7f781d<0x20u>);
NFS_DIAGNOSTIC_CODE(0x007f88ae, nfs::video::SetWord_7f781d<0x20u>);
NFS_BIND_CODE(0x007f88bb, nfs::video::SetByte_7f88bb<0x24u>);
NFS_DIAGNOSTIC_CODE(0x007f88bb, nfs::video::SetByte_7f88bb<0x24u>);
NFS_BIND_CODE(0x007f88c8, nfs::video::SetByte_7f88bb<0x25u>);
NFS_DIAGNOSTIC_CODE(0x007f88c8, nfs::video::SetByte_7f88bb<0x25u>);
NFS_BIND_CODE(0x007f88d5, nfs::video::SetByte_7f88bb<0x26u>);
NFS_DIAGNOSTIC_CODE(0x007f88d5, nfs::video::SetByte_7f88bb<0x26u>);
NFS_BIND_CODE(0x007f88e2, nfs::video::SetByte_7f88bb<0x27u>);
NFS_DIAGNOSTIC_CODE(0x007f88e2, nfs::video::SetByte_7f88bb<0x27u>);
