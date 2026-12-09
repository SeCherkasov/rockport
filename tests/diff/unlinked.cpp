// Definitions for the names our own files reach for but the stand does not
// carry.
//
// A file goes into DIFF_OURS because one function in it is being compared,
// and the linker then wants every name the whole file mentions -- its
// neighbours' calls included. Pulling those files in too pulls in theirs, and
// the stand ends up carrying half the game to compare one function.
//
// So the names are defined here instead, and each one traps. Nothing is
// silently faked: if a body under comparison ever reaches one of these, the
// stand dies on the spot with a clear stack rather than answering from a stub.
// A name leaves this file the moment a case needs it for real -- then its
// file joins DIFF_OURS and the entry here goes.

#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"

namespace nfs::frontend {
void NFS_THISCALL Measure_573170(void*) { __builtin_trap(); }
}  // namespace nfs::frontend

namespace nfs::memory {
void ObjPoolFree(ObjPool*, void*) { __builtin_trap(); }
void* NFS_THISCALL FastMemAlloc(FastMem*, unsigned, const char*) {
    __builtin_trap();
}
void NFS_THISCALL FastMemFree(FastMem*, void*, unsigned, const char*) {
    __builtin_trap();
}
void HeapFree(void*) { __builtin_trap(); }
void* HeapAllocNamed(unsigned, const char*, const char*, unsigned) {
    __builtin_trap();
}
}  // namespace nfs::memory

namespace nfs::message {
unsigned* MSetCopAutoSpawnMode__GetKind(unsigned*) { __builtin_trap(); }
}  // namespace nfs::message

namespace nfs::stl {
void RotateWords(void*, void*, void*) { __builtin_trap(); }
}  // namespace nfs::stl

namespace nfs::stl {
struct Element;
struct Vector8;
Element* NFS_THISCALL InsertNPairs(Vector8*, Element*, unsigned,
                                   const Element*) {
    __builtin_trap();
}
void* NFS_THISCALL ListLinkTail(void*, unsigned) { __builtin_trap(); }
}  // namespace nfs::stl

namespace nfs::straight {
void NFS_THISCALL ClearRun_576bd0(void*) { __builtin_trap(); }
}  // namespace nfs::straight

namespace nfs::str {
int Format(char*, const char*, ...) { __builtin_trap(); }
unsigned HashFormatted(const char*, ...) { __builtin_trap(); }
}  // namespace nfs::str

namespace nfs::sweep22 {
float NFS_THISCALL CharWidth_586050(void*, unsigned, int, unsigned) {
    __builtin_trap();
}
void NFS_THISCALL SpreadRow_589f10(void*) { __builtin_trap(); }
}  // namespace nfs::sweep22

namespace nfs::lua {
void PushString(void*, const char*) { __builtin_trap(); }
}  // namespace nfs::lua

// The collision observer of src/platform/win32/collidewatch.cpp. It is our own
// instrumentation, not the game's, and the stand does not carry the platform
// layer. The query answers `false` because that is the truth here and not a
// stub: nothing in the stand turns the observer on, and `false` is exactly
// what the module answers when the config line is absent. ReportBuild traps,
// because with the observer off nothing may ever reach it.
namespace nfs {
bool CollideWatchOn() { return false; }
void ReportBuild(const void*, const void*) { __builtin_trap(); }
}  // namespace nfs
