#pragma once

#include "core/original.h"

#define NFS_RAISE_CXX_EXCEPTION_SYMBOL "nfs_raise_cxx_exception"
#define NFS_FILTER_CXX_RETHROW_SYMBOL "nfs_filter_cxx_rethrow"

namespace nfs::runtime {
// Native callers supply a two-word stdcall frame. If the platform service
// returns, the original entry forwards its raw EAX to the caller.
unsigned NFS_STDCALL RaiseCxxException(void* object, const void* throwInfo)
    __asm__(NFS_RAISE_CXX_EXCEPTION_SYMBOL);

int FilterCxxRethrow(const void* exceptionPointers)
    __asm__(NFS_FILTER_CXX_RETHROW_SYMBOL);
}  // namespace nfs::runtime
