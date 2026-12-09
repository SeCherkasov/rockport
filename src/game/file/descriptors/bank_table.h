#pragma once

namespace nfs::file::descriptor_detail {

inline constexpr int kBankCount = 64;
static_assert(sizeof(unsigned char*) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_DESCRIPTOR_BANK_TABLE_OPERAND "nfs_descriptor_bank_table"
// The native setmode frame addresses these same slots without a C++ call.
extern unsigned char* banks[kBankCount] __asm__(NFS_DESCRIPTOR_BANK_TABLE_OPERAND);
#else
#define NFS_DESCRIPTOR_BANK_TABLE_OPERAND "0x009c5340"
#endif

inline unsigned char** BankSlots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return banks;
#else
    return reinterpret_cast<unsigned char**>(0x009c5340u);
#endif
}

}  // namespace nfs::file::descriptor_detail
