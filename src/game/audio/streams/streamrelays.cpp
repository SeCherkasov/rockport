#include "game/file/async/operations.h"
#include "game/audio/streams/stream_request_lifecycle.h"
#include "core/hook.h"
#include "core/original.h"

// The first row of relays the sound library's table at 0x0081AD4D points
// at: each is `push ebp; mov ebp,esp; pop ebp; jmp <second relay>`, nine
// bytes, and the second relay (0x00862BDA..0x00862CFA, the same shape)
// jumps on to the file or stream function. The caller's words pass through
// untouched, so each body calls the second relay with the same words and
// hands its answer back. Every final target is cdecl; the arity and the
// answer are the final target's (listed at each registration).

namespace nfs::audio {

template <unsigned Target, class Result, class... Args>
Result TableRelay_862ab1(Args... args) {
    return ::nfs::CodeAt<Result(Args...)>(Target)(args...);
}

}  // namespace nfs::audio

// 0x00862AB1 -> 0x00862BDA -> 0x007ED90B: one word ([ebp+0x8]).
NFS_BIND_CODE(0x00862ab1,
            nfs::audio::TableRelay_862ab1<0x00862bdau,
                                          int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862ab1,
            nfs::audio::TableRelay_862ab1<0x00862bdau,
                                          int, void*>);
// The file operation reads one word and returns EDX:EAX through both relays.
NFS_BIND_CODE(0x00862ad5, nfs::file::FileOperations::Complete);
NFS_DIAGNOSTIC_CODE(0x00862ad5, nfs::file::FileOperations::Complete);
// 0x00862ADE -> 0x00862C19 -> FILESYS_open 0x007EE03A: four words.
NFS_BIND_CODE(0x00862ade,
            nfs::audio::TableRelay_862ab1<0x00862c19u,
                                          unsigned, const char*, unsigned,
                                          unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862ade,
            nfs::audio::TableRelay_862ab1<0x00862c19u,
                                          unsigned, const char*, unsigned,
                                          unsigned, unsigned>);
// 0x00862AE7 -> 0x00862C22 -> FILESYS_close 0x007EDB59: three words.
NFS_BIND_CODE(0x00862ae7,
            nfs::audio::TableRelay_862ab1<0x00862c22u,
                                          unsigned, void*, unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862ae7,
            nfs::audio::TableRelay_862ab1<0x00862c22u,
                                          unsigned, void*, unsigned, unsigned>);
// 0x00862AF0 -> 0x00862C2B -> 0x007EDB85: six words.
NFS_BIND_CODE(0x00862af0,
            nfs::audio::TableRelay_862ab1<0x00862c2bu,
                                          unsigned, void*, unsigned, unsigned,
                                          unsigned, unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862af0,
            nfs::audio::TableRelay_862ab1<0x00862c2bu,
                                          unsigned, void*, unsigned, unsigned,
                                          unsigned, unsigned, unsigned>);
// 0x00862B2F -> 0x00862C73 -> 0x004B2B70: three words.
NFS_BIND_CODE(0x00862b2f,
            nfs::audio::TableRelay_862ab1<0x00862c73u,
                                          int, int, int, int>);
NFS_DIAGNOSTIC_CODE(0x00862b2f,
            nfs::audio::TableRelay_862ab1<0x00862c73u,
                                          int, int, int, int>);
// 0x00862B38 -> 0x00862C7C -> 0x004B2BA0: five words.
NFS_BIND_CODE(0x00862b38,
            nfs::audio::TableRelay_862ab1<0x00862c7cu,
                                          void*, int, int, int, void*, int>);
NFS_DIAGNOSTIC_CODE(0x00862b38,
            nfs::audio::TableRelay_862ab1<0x00862c7cu,
                                          void*, int, int, int, void*, int>);
// 0x00862B53 -> 0x00862C97 -> 0x004BB1D0: two words.
NFS_BIND_CODE(0x00862b53,
            nfs::audio::TableRelay_862ab1<0x00862c97u,
                                          int, void**, int>);
NFS_DIAGNOSTIC_CODE(0x00862b53,
            nfs::audio::TableRelay_862ab1<0x00862c97u,
                                          int, void**, int>);
// 0x00862B80 -> 0x00862CC4 -> STREAM_kill 0x004C48C0: one word.
NFS_BIND_CODE(0x00862b80,
            nfs::audio::TableRelay_862ab1<0x00862cc4u,
                                          int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862b80,
            nfs::audio::TableRelay_862ab1<0x00862cc4u,
                                          int, void*>);
// 0x00862B92 -> 0x00862CD6 -> STREAM_release 0x004BB220: two words.
NFS_BIND_CODE(0x00862b92,
            nfs::audio::StreamRequestLifecycle::ReleaseEntry);
NFS_DIAGNOSTIC_CODE(0x00862b92,
            nfs::audio::StreamRequestLifecycle::ReleaseEntry);
// 0x00862B9B -> 0x00862CDF -> 0x004B30E0: one word.
NFS_BIND_CODE(0x00862b9b,
            nfs::audio::TableRelay_862ab1<0x00862cdfu,
                                          unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862b9b,
            nfs::audio::TableRelay_862ab1<0x00862cdfu,
                                          unsigned, void*>);
// 0x00862BA4 -> 0x00862CE8 -> 0x004B3100: one word.
NFS_BIND_CODE(0x00862ba4,
            nfs::audio::TableRelay_862ab1<0x00862ce8u,
                                          unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862ba4,
            nfs::audio::TableRelay_862ab1<0x00862ce8u,
                                          unsigned, void*>);
// 0x00862BB6 -> 0x00862CFA -> 0x004B3150: one word.
NFS_BIND_CODE(0x00862bb6,
            nfs::audio::TableRelay_862ab1<0x00862cfau,
                                          int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862bb6,
            nfs::audio::TableRelay_862ab1<0x00862cfau,
                                          int, void*>);
