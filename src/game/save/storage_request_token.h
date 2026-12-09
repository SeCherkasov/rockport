#pragma once

#include "core/opaque.h"

namespace nfs::save {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned storageRequestToken;
#endif

template<class Word>
Word& SaveRequestToken() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *::nfs::OpaqueAt<Word>(0x009bb548u);
#else
    return *::nfs::Opaque(reinterpret_cast<Word*>(&storageRequestToken));
#endif
}

}  // namespace nfs::save
