#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/win32/strmtrap.h"

namespace nfs::video {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007FFAA6, 330 bytes. The reverse of 0x007FE7F5: centre the decoded
// picture (width +0x40, height +0x44, planes +0x78/+0x7C/+0x80 at
// `offset`, strides +0x98/+0x9C) inside a surface (pitch +0x0, rows +0x4,
// chroma pitch +0xC, planes +0x18/+0x1C/+0x20). The luma margins are
// halved unsigned; the chroma ones halve those again signed (cdq; sub;
// sar). Chroma rows and widths are the luma ones shifted right by one,
// both read again for every row. cdecl, bare ret.
void CentrePicture_7ffaa6(void* picture, unsigned offset, void* surface) {
    const unsigned top =
        (At<unsigned>(surface, 0x4) - At<unsigned>(picture, 0x44)) >> 1;
    const unsigned left =
        (At<unsigned>(surface, 0x0) - At<unsigned>(picture, 0x40)) >> 1;
    const unsigned char* source = At<unsigned char*>(picture, 0x78) + offset;
    unsigned char* destination = At<unsigned char*>(surface, 0x18) +
                                 At<unsigned>(surface, 0x0) * top + left;
    for (unsigned row = 0; row < At<unsigned>(picture, 0x44); ++row) {
        ::nfs::CopyBlock(destination, source, At<unsigned>(picture, 0x40));
        destination += At<unsigned>(surface, 0x0);
        source += At<unsigned>(picture, 0x98);
    }
    const int chromaTop = static_cast<int>(top) / 2;
    const int chromaLeft = static_cast<int>(left) / 2;
    source = At<unsigned char*>(picture, 0x7c) + offset;
    destination = At<unsigned char*>(surface, 0x1c) +
                  At<unsigned>(surface, 0xc) * chromaTop + chromaLeft;
    for (unsigned row = 0; row < (At<unsigned>(picture, 0x44) >> 1); ++row) {
        ::nfs::CopyBlock(destination, source,
                         At<unsigned>(picture, 0x40) >> 1);
        destination += At<unsigned>(surface, 0xc);
        source += At<unsigned>(picture, 0x9c);
    }
    source = At<unsigned char*>(picture, 0x80) + offset;
    destination = At<unsigned char*>(surface, 0x20) +
                  At<unsigned>(surface, 0xc) * chromaTop + chromaLeft;
    for (unsigned row = 0; row < (At<unsigned>(picture, 0x44) >> 1); ++row) {
        ::nfs::CopyBlock(destination, source,
                         At<unsigned>(picture, 0x40) >> 1);
        destination += At<unsigned>(surface, 0xc);
        source += At<unsigned>(picture, 0x9c);
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007ffaa6, nfs::video::CentrePicture_7ffaa6);
NFS_DIAGNOSTIC_CODE(0x007ffaa6, nfs::video::CentrePicture_7ffaa6);
