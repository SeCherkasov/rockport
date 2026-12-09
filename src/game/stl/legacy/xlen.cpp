#include "game/stl/legacy/xlen.h"

#include "core/hook.h"

// std::_Xlen, as MSVC 7.1 instantiated it: fifty-seven copies of one function
// that differ in nothing but the address their exception frame carries. Fifty-
// six of them say "vector<T> too long" and one -- 0x0070FAB0 -- says
// "deque<T> too long"; the length beside the literal is its own, eighteen
// characters against seventeen, and both are template parameters here.
//
// The function is the throw and nothing else. It has no arguments, it never
// returns, and its whole body is: build an MSVC string over the literal, hand
// that to the length_error constructor, plant the derived vtable over the base
// one the constructor left, and call _CxxThrowException. All three of those are
// ours already, and since 14 September so is 0x004303B0 itself
// (stl/stringassign.cpp) -- which is why the call below is `CodeAt` and not
// `OriginalAt`: the address now carries our own jump.
//
// The string's own shape is read from 0x004303B0, which the original calls to
// fill it: the allocator takes the first word, the small-string buffer runs
// from +0x04, the size sits at +0x14 and the capacity at +0x18. The three
// stores before the call are the empty string the assign then overwrites, and
// they are kept in the original's order.
//
// What is not reproduced is the original's SEH frame -- the `push -1; push
// handler; mov fs:0,esp` at the head and the `mov [frame-4],0` in the middle.
// It exists to destroy the string and the exception object while the throw
// unwinds past this frame, and there is no way to write it here: the funclet it
// names is compiled against the original's own stack layout. The consequence is
// exactly two heap blocks leaked per throw, on a path that ends the game
// anyway -- reaching it takes a vector of 0x3FFFFFFF elements. The owned
// exception constructor separately unwinds its partially constructed base.

NFS_BIND_CODE(0x00434020, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00434020, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00434090, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00434090, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00434380, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00434380, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435580, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435580, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435630, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435630, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435840, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435840, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435a60, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435a60, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435b20, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435b20, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435b90, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435b90, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435c00, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435c00, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435c70, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435c70, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435ce0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435ce0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435d50, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435d50, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00435dc0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00435dc0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0045b450, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0045b450, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x004ccf20, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x004ccf20, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x004ccf90, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x004ccf90, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x004cd620, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x004cd620, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x004cd6f0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x004cd6f0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x004cd760, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x004cd760, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x004f9d90, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x004f9d90, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0050b130, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0050b130, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005d6360, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005d6360, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005d64f0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005d64f0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005d65a0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005d65a0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005d6670, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005d6670, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005ef710, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005ef710, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005ef780, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005ef780, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005ef7f0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005ef7f0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005efa10, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005efa10, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x005f0040, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x005f0040, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x006167e0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x006167e0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00616850, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00616850, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00616b20, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00616b20, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00661db0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00661db0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00681760, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00681760, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x006e2bb0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x006e2bb0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x006e3200, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x006e3200, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x006e3270, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x006e3270, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x006fa050, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x006fa050, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x006fa0c0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x006fa0c0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x006fa130, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x006fa130, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0070f900, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0070f900, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0070fab0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Deque>);
NFS_DIAGNOSTIC_CODE(0x0070fab0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Deque>);
NFS_BIND_CODE(0x00710150, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00710150, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x007101c0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x007101c0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00710280, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00710280, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00710370, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00710370, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00710590, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00710590, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x00710600, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x00710600, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0075c950, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0075c950, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0075cb70, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0075cb70, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0077d4a0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0077d4a0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0077d510, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0077d510, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0077d580, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0077d580, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0077d5f0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0077d5f0, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_BIND_CODE(0x0077d660, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
NFS_DIAGNOSTIC_CODE(0x0077d660, nfs::stl::ThrowLengthError<nfs::stl::LengthErrorContainer::Vector>);
