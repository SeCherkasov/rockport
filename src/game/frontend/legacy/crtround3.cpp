#include "core/hook.h"

// Byte copies of two frontend leaves in other units, registered against
// the existing functions; nothing refers to either copy.

namespace nfs::frontend {

// frontend/crtround2.cpp.
long double Log_5c5780(float value);
// frontend/rows.cpp.
unsigned MinusOne_5102d0();

}  // namespace nfs::frontend

// 0x006E7A30, 11 bytes, zPhysicsBehaviors.obj: `fld [esp+4]; fldln2;
// fxch; fyl2x; ret`.
NFS_BIND_CODE(0x006e7a30, nfs::frontend::Log_5c5780);
NFS_DIAGNOSTIC_CODE(0x006e7a30, nfs::frontend::Log_5c5780);
// 0x006BCCF0, 4 bytes, zPlatform.obj: `or eax,-1; ret`.
NFS_BIND_CODE(0x006bccf0, nfs::frontend::MinusOne_5102d0);
NFS_DIAGNOSTIC_CODE(0x006bccf0, nfs::frontend::MinusOne_5102d0);
