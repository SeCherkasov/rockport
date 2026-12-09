#include "game/file/archives/block_decompression.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::file {
unsigned UnpackRawBlock_650160(const void* block, void* destination) {
    return BlockDecompressor::DecodeRaw(block, destination);
}
int Unpack_6500f0(const void* block, void* destination) {
    return BlockDecompressor::DecodeHuffman(block, destination);
}
unsigned OldLZDecompress(const void* block, void* destination) {
    return CompDecoder::Decode(block, destination);
}
unsigned char* CopyForwardBody_64da00(unsigned char* destination,
                                     const unsigned char* source, int count) {
    return BlockDecompressor::CopyForward(destination, source, count);
}

// Source in EAX, destination in the sole cdecl stack word; full EAX result.
NFS_TAKE_EAX_CDECL_R(1, int, HuffDecode_64dca0,
    ([[maybe_unused]] const unsigned char* source,
     [[maybe_unused]] unsigned char* destination),
    HuffmanDecoder::Decode)

// Destination EAX, source EDX, count EDI; no stack arguments, pointer result.
NFS_TAKE_EAX_EDX_EDI_CDECL_R(0, unsigned char*, CopyForward_64da00,
    ([[maybe_unused]] unsigned char* destination,
     [[maybe_unused]] const unsigned char* source,
     [[maybe_unused]] int count),
    BlockDecompressor::CopyForward)
}  // namespace nfs::file

namespace nfs::sweep01 {
int Decompress_64db40(const void* source, void* destination) {
    return file::JdlzDecoder::Decode(source, destination);
}
}  // namespace nfs::sweep01

NFS_BIND_CODE(0x00650160, nfs::file::UnpackRawBlock_650160);
NFS_DIAGNOSTIC_CODE(0x00650160, nfs::file::UnpackRawBlock_650160);
NFS_BIND_CODE(0x006500f0, nfs::file::Unpack_6500f0);
NFS_DIAGNOSTIC_CODE(0x006500f0, nfs::file::Unpack_6500f0);
NFS_BIND_CODE(0x006501f0, nfs::file::OldLZDecompress);
NFS_DIAGNOSTIC_CODE(0x006501f0, nfs::file::OldLZDecompress);
NFS_BIND_CODE(0x0064db40, nfs::sweep01::Decompress_64db40);
NFS_DIAGNOSTIC_CODE(0x0064db40, nfs::sweep01::Decompress_64db40);
NFS_BIND_CODE(0x0064dca0, nfs::file::HuffDecode_64dca0);
NFS_DIAGNOSTIC_CODE(0x0064dca0, nfs::file::HuffDecode_64dca0);
NFS_BIND_CODE(0x0064da00, nfs::file::CopyForward_64da00);
NFS_DIAGNOSTIC_CODE(0x0064da00, nfs::file::CopyForward_64da00);
