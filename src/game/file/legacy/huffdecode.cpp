#include "game/file/archives/block_decompression.h"
#include "core/hook.h"

namespace nfs::file {

// The 64E920 compatibility entry takes destination before source. Keep that
// cdecl packet while calling the existing decoder in its source-first order.
int __attribute__((force_align_arg_pointer)) HuffDecode_64e920(
    void* destination, const void* source) {
    return HuffmanDecoder::Decode(static_cast<const unsigned char*>(source),
                                  static_cast<unsigned char*>(destination));
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0064e920, nfs::file::HuffDecode_64e920);
NFS_DIAGNOSTIC_CODE(0x0064e920, nfs::file::HuffDecode_64e920);
