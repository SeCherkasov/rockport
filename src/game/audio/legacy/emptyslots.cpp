#include "core/hook.h"
#include "core/original.h"

// Bodies of the sound system shorter than a jump (NFS_BIND_ENTRY,
// core/hook.h): the ASI module leaves them to the original, the self-boot
// executable calls these. Where the original only returns, the body here
// is void so that eax comes back as it came in, as it does there.

namespace nfs::audio {

// Cells 0x0090BBB4..0x0090BBBC and 0x0090BBE4..0x0090BBEC of the voice
// parameter setters at 0x0090BB90: the setters for parameters this build
// does not keep. Cdecl, `ret`.
void Nothing_819fbc() {}
void Nothing_81a32f() {}

// Slot 4 of the allocator table at 0x008C6210; `xor eax,eax; ret`.
int NFS_THISCALL Nothing_83155d(void*) { return 0; }

// The profiling hook audio/deviceprops.cpp installs at 0x009C20E0 when
// nobody else has; `ret`.
void Nothing_81d73d() {}

// The heap map's finisher, audio/heapmap.cpp; `xor eax,eax; ret`.
int Finish_81ef5e(char*, int) { return 0; }

// The per-pass hook audio/voiceservice.cpp calls; `ret`.
void Nothing_81f025() {}

// The two module probes audio/modulestates.cpp calls, and the prepare
// step audio/devicetables.cpp asks: `push -15; pop eax; ret`, a refusal
// in this build.
int Refuse_81f9b6() { return -15; }
int Refuse_81f9be() { return -15; }
int Refuse_822424() { return -15; }

// The readiness probe audio/voicesettle.cpp waits on: `xor eax,eax;
// inc eax; ret`, always ready.
int Ready_822352() { return 1; }

// The voice slot block audio/devicetables.cpp and
// audio/movevoicetoidle.cpp ask for, the registration they make and the
// drop: `xor eax,eax; ret` each, nothing kept in this build.
int Nothing_8224d5() { return 0; }
int Nothing_8224d8(int, void*) { return 0; }
int Nothing_8224db(int) { return 0; }

}  // namespace nfs::audio

NFS_BIND_ENTRY(0x00819fbc, nfs::audio::Nothing_819fbc);
NFS_BIND_ENTRY(0x0081a32f, nfs::audio::Nothing_81a32f);
NFS_BIND_ENTRY(0x0083155d, nfs::audio::Nothing_83155d);
NFS_BIND_ENTRY(0x0081d73d, nfs::audio::Nothing_81d73d);
NFS_BIND_ENTRY(0x0081ef5e, nfs::audio::Finish_81ef5e);
NFS_BIND_ENTRY(0x0081f025, nfs::audio::Nothing_81f025);
NFS_BIND_ENTRY(0x0081f9b6, nfs::audio::Refuse_81f9b6);
NFS_BIND_ENTRY(0x0081f9be, nfs::audio::Refuse_81f9be);
NFS_BIND_ENTRY(0x00822424, nfs::audio::Refuse_822424);
NFS_BIND_ENTRY(0x00822352, nfs::audio::Ready_822352);
NFS_BIND_ENTRY(0x008224d5, nfs::audio::Nothing_8224d5);
NFS_BIND_ENTRY(0x008224d8, nfs::audio::Nothing_8224d8);
NFS_BIND_ENTRY(0x008224db, nfs::audio::Nothing_8224db);
