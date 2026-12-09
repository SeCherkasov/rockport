#include "game/containers/word_range.h"
#include "game/stl/vectors/vector.h"

#include "core/hook.h"

// vector::_Ucopy and vector::_Ufill, twenty-four instantiations of each.
//
// The bodies are in vector.h; what is here is the pairing of each address with
// the free function that instantiation forwards to. All forty-eight are the
// same bytes apart from that one call, and every target is already restored, so
// none of them needs to reach back into the original.
//
// Fill instantiations share the typed raw-word count operation.

// uninitialized_copy
NFS_BIND_CODE(0x004c9880, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x004c9880, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x004c98b0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x004c98b0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x004c98e0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x004c98e0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005ece20, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ece20, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005ece50, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ece50, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005ece80, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ece80, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005eceb0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005eceb0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x00612df0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x00612df0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x00612e20, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x00612e20, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x006438f0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x006438f0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x006f6940, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x006f6940, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x006f6970, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x006f6970, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b690, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b690, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b840, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b840, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b870, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b870, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b8a0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b8a0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b8d0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b8d0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b900, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b900, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x00758a70, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x00758a70, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x00758aa0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x00758aa0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0077c9f0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0077c9f0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0077ca80, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0077ca80, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0077cb10, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0077cb10, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0077cb40, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0077cb40, nfs::stl::Ucopy<::nfs::containers::CopyWords>);

// uninitialized_fill_n
NFS_BIND_CODE(0x004cba40, nfs::stl::Ufill<nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x004cba40, nfs::stl::Ufill<nfs::containers::FillWords>);
NFS_BIND_CODE(0x004cba70, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x004cba70, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x004cbaa0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x004cbaa0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x005ee660, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x005ee660, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x005ee690, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x005ee690, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x005ee6c0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x005ee6c0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x005ee6f0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x005ee6f0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x00613600, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x00613600, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x00613630, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x00613630, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x00644790, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x00644790, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x006f7ae0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x006f7ae0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x006f7b10, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x006f7b10, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0070de90, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0070de90, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0070dec0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0070dec0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0070def0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0070def0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0070df20, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0070df20, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0070df50, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0070df50, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0070df80, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0070df80, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0075aa30, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0075aa30, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0075aa60, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0075aa60, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0077d0e0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0077d0e0, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0077d110, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0077d110, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0077d140, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0077d140, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0077d170, nfs::stl::Ufill<::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x0077d170, nfs::stl::Ufill<::nfs::containers::FillWords>);

