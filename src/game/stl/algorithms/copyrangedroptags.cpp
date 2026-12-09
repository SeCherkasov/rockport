#include "game/containers/word_range.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape16 {

// Through the address rather than by name: MSVC instantiated this copy anew
// for every container it was asked for, so each shape here reaches a copy of
// its own with a plain `call`, and the address the shape carries is the one
// the original calls. By name the call would land in our body whatever stands
// at that address, which is the defect `make byname` exists to name.

// A copy in front of which MSVC laid two arguments nobody reads. Counting the
// stack says what they are: the original reserves a slot with `push ecx`, sets
// one byte of it, and hands that slot and a raw ecx to the copy as the fourth
// and fifth arguments -- the pair of tags MSVC gave every range algorithm to
// pick an overload by. The three it takes off its own caller go first and are
// the whole of the work; `ret 0xc` says there are three of them, that the
// object is not among them -- so this is not a method -- and that the function
// takes them off the stack itself, which is stdcall and not cdecl. Read as
// cdecl it left twelve bytes on every caller's stack; `make abi` named it in
// one run, and a run of the game would have named it days later somewhere else.
unsigned* NFS_STDCALL CopyRangeDropTags(unsigned* first, unsigned* last, unsigned* dest) {
    return ::nfs::containers::CopyWords(first, last, dest);
}

}  // namespace nfs::shape16

namespace {

NFS_BIND_CODE(0x0042d790, nfs::shape16::CopyRangeDropTags);
NFS_DIAGNOSTIC_CODE(0x0042d790, nfs::shape16::CopyRangeDropTags);
NFS_BIND_CODE(0x0042d7c0, nfs::shape16::CopyRangeDropTags);
NFS_DIAGNOSTIC_CODE(0x0042d7c0, nfs::shape16::CopyRangeDropTags);
NFS_BIND_CODE(0x0042d7f0, nfs::shape16::CopyRangeDropTags);
NFS_DIAGNOSTIC_CODE(0x0042d7f0, nfs::shape16::CopyRangeDropTags);
NFS_BIND_CODE(0x0042d840, nfs::shape16::CopyRangeDropTags);
NFS_DIAGNOSTIC_CODE(0x0042d840, nfs::shape16::CopyRangeDropTags);
NFS_BIND_CODE(0x0042d870, nfs::shape16::CopyRangeDropTags);
NFS_DIAGNOSTIC_CODE(0x0042d870, nfs::shape16::CopyRangeDropTags);
NFS_BIND_CODE(0x0042d8a0, nfs::shape16::CopyRangeDropTags);
NFS_DIAGNOSTIC_CODE(0x0042d8a0, nfs::shape16::CopyRangeDropTags);
NFS_BIND_CODE(0x0042d8d0, nfs::shape16::CopyRangeDropTags);
NFS_DIAGNOSTIC_CODE(0x0042d8d0, nfs::shape16::CopyRangeDropTags);

}  // namespace
