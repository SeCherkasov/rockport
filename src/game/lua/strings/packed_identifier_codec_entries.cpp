#include "game/lua/strings/packed_identifier_codec.h"
#include "core/hook.h"

namespace nfs::lua {
// The original encoder advances its own second formal word after each byte.
int __attribute__((naked, noipa)) EncodeIdentifier_603d90(const char*, unsigned char*) {
    asm volatile("leal 8(%%esp),%%edx\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&PackedIdentifierCodec::EncodeIncoming) : "memory");
}
int DecodeIdentifier_603e40(const unsigned char* input, unsigned char* output) {
    return PackedIdentifierCodec::Decode(input, output);
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00603d90, nfs::lua::EncodeIdentifier_603d90);
NFS_DIAGNOSTIC_CODE(0x00603d90, nfs::lua::EncodeIdentifier_603d90);
NFS_BIND_CODE(0x00603e40, nfs::lua::DecodeIdentifier_603e40);
NFS_DIAGNOSTIC_CODE(0x00603e40, nfs::lua::DecodeIdentifier_603e40);
