#include "game/file/async/operations.h"
#include "game/audio/streams/stream_request_lifecycle.h"
#include "core/hook.h"
#include "core/original.h"

// The rest of the two rows of relays the sound library's table at
// 0x0081AD4D points at (belongs next to src/game/audio/streams/streamrelays.cpp,
// which holds the first thirteen of the first row). Each is nine bytes of
// `push ebp; mov ebp,esp; pop ebp; jmp <next>`: the first row
// (0x00862AB1..0x00862BD1) jumps to the second (0x00862BDA..0x00862D0C),
// and the second to the file or stream function. The caller's words pass
// through untouched, so each body calls the next hop with the same words
// and hands its answer back; GCC emits a tail jump (`mov $next,%eax;
// jmp *%eax`), and every final target was read to take its words from the
// stack only, never from eax, ecx or edx. Every final target is cdecl; the
// arity and the answer are the final target's (listed at each
// registration). Answers are word-wide so eax passes through, and the
// completion answer of 0x007EDAB2 (edx:eax) is 64 bits wide.

namespace nfs::audio {

template <unsigned Target, class Result, class... Args>
Result Relay_862aba(Args... args) {
    return ::nfs::CodeAt<Result(Args...)>(Target)(args...);
}

}  // namespace nfs::audio

// First row.
// 0x00862ABA -> 0x00862BE3 -> 0x007EDABB: two words (handle, callback).
NFS_BIND_CODE(0x00862aba,
            nfs::audio::Relay_862aba<0x00862be3u, unsigned, int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862aba,
            nfs::audio::Relay_862aba<0x00862be3u, unsigned, int, void*>);
// 0x00862AC3 -> 0x00862BEC -> 0x007EDB0E: two words.
NFS_BIND_CODE(0x00862ac3,
            nfs::audio::Relay_862aba<0x00862becu, unsigned, int, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862ac3,
            nfs::audio::Relay_862aba<0x00862becu, unsigned, int, unsigned>);
// 0x00862ACC -> 0x00862BFE -> FILESYS_waitop 0x007ED9A6: one word.
NFS_BIND_CODE(0x00862acc,
            nfs::audio::Relay_862aba<0x00862bfeu, int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862acc,
            nfs::audio::Relay_862aba<0x00862bfeu, int, void*>);
// 0x00862AF9 -> 0x00862C3D -> 0x007EDC2A: three words.
NFS_BIND_CODE(0x00862af9,
            nfs::audio::Relay_862aba<0x00862c3du, unsigned, void*, unsigned,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862af9,
            nfs::audio::Relay_862aba<0x00862c3du, unsigned, void*, unsigned,
                                     unsigned>);
// 0x00862B02 -> 0x00862C46 -> 0x007ECE6A: five words.
NFS_BIND_CODE(0x00862b02,
            nfs::audio::Relay_862aba<0x00862c46u, int, int, int, void*, int,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862b02,
            nfs::audio::Relay_862aba<0x00862c46u, int, int, int, void*, int,
                                     unsigned>);
// 0x00862B0B -> 0x00862C4F -> FILESYS_writesync 0x007ECE9E: five words.
NFS_BIND_CODE(0x00862b0b,
            nfs::audio::Relay_862aba<0x00862c4fu, int, int, int, void*, int,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862b0b,
            nfs::audio::Relay_862aba<0x00862c4fu, int, int, int, void*, int,
                                     unsigned>);
// 0x00862B14 -> 0x00862C58 -> 0x007ECECC: two words.
NFS_BIND_CODE(0x00862b14,
            nfs::audio::Relay_862aba<0x00862c58u, int, void*, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862b14,
            nfs::audio::Relay_862aba<0x00862c58u, int, void*, unsigned>);
// 0x00862B1D -> 0x00862C61 -> 0x007ECEF7: two words.
NFS_BIND_CODE(0x00862b1d,
            nfs::audio::Relay_862aba<0x00862c61u, int, void*, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862b1d,
            nfs::audio::Relay_862aba<0x00862c61u, int, void*, unsigned>);
// 0x00862B26 -> 0x00862C6A -> 0x007ECF1C: two words.
NFS_BIND_CODE(0x00862b26,
            nfs::audio::Relay_862aba<0x00862c6au, int, void*, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862b26,
            nfs::audio::Relay_862aba<0x00862c6au, int, void*, unsigned>);
// 0x00862B41 -> 0x00862C85 -> 0x004C7F30: one word.
NFS_BIND_CODE(0x00862b41,
            nfs::audio::Relay_862aba<0x00862c85u, unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862b41,
            nfs::audio::Relay_862aba<0x00862c85u, unsigned, void*>);
// 0x00862B4A -> 0x00862C8E -> 0x004B2E10: three words.
NFS_BIND_CODE(0x00862b4a,
            nfs::audio::Relay_862aba<0x00862c8eu, unsigned, void*, int,
                                     int>);
NFS_DIAGNOSTIC_CODE(0x00862b4a,
            nfs::audio::Relay_862aba<0x00862c8eu, unsigned, void*, int,
                                     int>);
// 0x00862B5C -> 0x00862CA0 -> 0x004B2E40: two words.
NFS_BIND_CODE(0x00862b5c,
            nfs::audio::Relay_862aba<0x00862ca0u, unsigned, void*, int>);
NFS_DIAGNOSTIC_CODE(0x00862b5c,
            nfs::audio::Relay_862aba<0x00862ca0u, unsigned, void*, int>);
// 0x00862B65 -> 0x00862CA9 -> 0x004B2ED0: four words.
NFS_BIND_CODE(0x00862b65,
            nfs::audio::Relay_862aba<0x00862ca9u, unsigned, void*,
                                     const char*, unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862b65,
            nfs::audio::Relay_862aba<0x00862ca9u, unsigned, void*,
                                     const char*, unsigned, unsigned>);
// 0x00862B6E -> 0x00862CB2 -> 0x004B2F80: four words.
NFS_BIND_CODE(0x00862b6e,
            nfs::audio::Relay_862aba<0x00862cb2u, unsigned, void*, void*,
                                     unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862b6e,
            nfs::audio::Relay_862aba<0x00862cb2u, unsigned, void*, void*,
                                     unsigned, unsigned>);
// 0x00862B77 -> 0x00862CBB -> STREAM_cancelrequest 0x004C4690: two words.
NFS_BIND_CODE(0x00862b77,
            nfs::audio::StreamRequestLifecycle::CancelEntry);
NFS_DIAGNOSTIC_CODE(0x00862b77,
            nfs::audio::StreamRequestLifecycle::CancelEntry);
// 0x00862B89 -> 0x00862CCD -> 0x004B3030: one word.
NFS_BIND_CODE(0x00862b89,
            nfs::audio::Relay_862aba<0x00862ccdu, void*, void*>);
NFS_DIAGNOSTIC_CODE(0x00862b89,
            nfs::audio::Relay_862aba<0x00862ccdu, void*, void*>);
// 0x00862BAD -> 0x00862CF1 -> 0x004B3120: one word (the answer is al).
NFS_BIND_CODE(0x00862bad,
            nfs::audio::Relay_862aba<0x00862cf1u, unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862bad,
            nfs::audio::Relay_862aba<0x00862cf1u, unsigned, void*>);
// 0x00862BBF -> 0x00862D03 -> 0x004B3170: one word.
NFS_BIND_CODE(0x00862bbf,
            nfs::audio::Relay_862aba<0x00862d03u, void*, void*>);
NFS_DIAGNOSTIC_CODE(0x00862bbf,
            nfs::audio::Relay_862aba<0x00862d03u, void*, void*>);
// 0x00862BC8 -> 0x00862D0C -> 0x004B3190: one word.
NFS_BIND_CODE(0x00862bc8,
            nfs::audio::Relay_862aba<0x00862d0cu, void*, void*>);
NFS_DIAGNOSTIC_CODE(0x00862bc8,
            nfs::audio::Relay_862aba<0x00862d0cu, void*, void*>);
// 0x00862BD1 -> 0x00862D15 -> 0x004B3210: two words.
NFS_BIND_CODE(0x00862bd1,
            nfs::audio::Relay_862aba<0x00862d15u, void*, void*, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862bd1,
            nfs::audio::Relay_862aba<0x00862d15u, void*, void*, unsigned>);

// Second row.
// 0x00862BDA -> 0x007ED90B: one word.
NFS_BIND_CODE(0x00862bda,
            nfs::audio::Relay_862aba<0x007ed90bu, int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862bda,
            nfs::audio::Relay_862aba<0x007ed90bu, int, void*>);
// 0x00862BE3 -> 0x007EDABB: two words.
NFS_BIND_CODE(0x00862be3,
            nfs::audio::Relay_862aba<0x007edabbu, unsigned, int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862be3,
            nfs::audio::Relay_862aba<0x007edabbu, unsigned, int, void*>);
// 0x00862BEC -> 0x007EDB0E: two words.
NFS_BIND_CODE(0x00862bec,
            nfs::audio::Relay_862aba<0x007edb0eu, unsigned, int, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862bec,
            nfs::audio::Relay_862aba<0x007edb0eu, unsigned, int, unsigned>);
// 0x00862BF5 -> 0x007ED960: one word.
NFS_BIND_CODE(0x00862bf5,
            nfs::audio::Relay_862aba<0x007ed960u, unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862bf5,
            nfs::audio::Relay_862aba<0x007ed960u, unsigned, void*>);
// 0x00862BFE -> FILESYS_waitop 0x007ED9A6: one word.
NFS_BIND_CODE(0x00862bfe,
            nfs::audio::Relay_862aba<0x007ed9a6u, int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862bfe,
            nfs::audio::Relay_862aba<0x007ed9a6u, int, void*>);
// The file operation reads one word and returns EDX:EAX.
NFS_BIND_CODE(0x00862c07, nfs::file::FileOperations::Complete);
NFS_DIAGNOSTIC_CODE(0x00862c07, nfs::file::FileOperations::Complete);
// 0x00862C10 -> 0x007EDF53: three words.
NFS_BIND_CODE(0x00862c10,
            nfs::audio::Relay_862aba<0x007edf53u, unsigned, const char*,
                                     unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c10,
            nfs::audio::Relay_862aba<0x007edf53u, unsigned, const char*,
                                     unsigned, unsigned>);
// 0x00862C19 -> FILESYS_open 0x007EE03A: four words.
NFS_BIND_CODE(0x00862c19,
            nfs::audio::Relay_862aba<0x007ee03au, unsigned, const char*,
                                     unsigned, unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c19,
            nfs::audio::Relay_862aba<0x007ee03au, unsigned, const char*,
                                     unsigned, unsigned, unsigned>);
// 0x00862C22 -> FILESYS_close 0x007EDB59: three words.
NFS_BIND_CODE(0x00862c22,
            nfs::audio::Relay_862aba<0x007edb59u, unsigned, void*, unsigned,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c22,
            nfs::audio::Relay_862aba<0x007edb59u, unsigned, void*, unsigned,
                                     unsigned>);
// 0x00862C2B -> 0x007EDB85: six words.
NFS_BIND_CODE(0x00862c2b,
            nfs::audio::Relay_862aba<0x007edb85u, unsigned, void*, unsigned,
                                     unsigned, unsigned, unsigned,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c2b,
            nfs::audio::Relay_862aba<0x007edb85u, unsigned, void*, unsigned,
                                     unsigned, unsigned, unsigned,
                                     unsigned>);
// 0x00862C34 -> 0x007EDBF5: six words.
NFS_BIND_CODE(0x00862c34,
            nfs::audio::Relay_862aba<0x007edbf5u, unsigned, void*, unsigned,
                                     unsigned, unsigned, unsigned,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c34,
            nfs::audio::Relay_862aba<0x007edbf5u, unsigned, void*, unsigned,
                                     unsigned, unsigned, unsigned,
                                     unsigned>);
// 0x00862C3D -> 0x007EDC2A: three words.
NFS_BIND_CODE(0x00862c3d,
            nfs::audio::Relay_862aba<0x007edc2au, unsigned, void*, unsigned,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c3d,
            nfs::audio::Relay_862aba<0x007edc2au, unsigned, void*, unsigned,
                                     unsigned>);
// 0x00862C46 -> 0x007ECE6A: five words.
NFS_BIND_CODE(0x00862c46,
            nfs::audio::Relay_862aba<0x007ece6au, int, int, int, void*, int,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c46,
            nfs::audio::Relay_862aba<0x007ece6au, int, int, int, void*, int,
                                     unsigned>);
// 0x00862C4F -> FILESYS_writesync 0x007ECE9E: five words.
NFS_BIND_CODE(0x00862c4f,
            nfs::audio::Relay_862aba<0x007ece9eu, int, int, int, void*, int,
                                     unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c4f,
            nfs::audio::Relay_862aba<0x007ece9eu, int, int, int, void*, int,
                                     unsigned>);
// 0x00862C58 -> 0x007ECECC: two words.
NFS_BIND_CODE(0x00862c58,
            nfs::audio::Relay_862aba<0x007ececcu, int, void*, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c58,
            nfs::audio::Relay_862aba<0x007ececcu, int, void*, unsigned>);
// 0x00862C61 -> 0x007ECEF7: two words.
NFS_BIND_CODE(0x00862c61,
            nfs::audio::Relay_862aba<0x007ecef7u, int, void*, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c61,
            nfs::audio::Relay_862aba<0x007ecef7u, int, void*, unsigned>);
// 0x00862C6A -> 0x007ECF1C: two words.
NFS_BIND_CODE(0x00862c6a,
            nfs::audio::Relay_862aba<0x007ecf1cu, int, void*, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862c6a,
            nfs::audio::Relay_862aba<0x007ecf1cu, int, void*, unsigned>);
// 0x00862C73 -> 0x004B2B70: three words.
NFS_BIND_CODE(0x00862c73,
            nfs::audio::Relay_862aba<0x004b2b70u, int, int, int, int>);
NFS_DIAGNOSTIC_CODE(0x00862c73,
            nfs::audio::Relay_862aba<0x004b2b70u, int, int, int, int>);
// 0x00862C7C -> 0x004B2BA0: five words.
NFS_BIND_CODE(0x00862c7c,
            nfs::audio::Relay_862aba<0x004b2ba0u, void*, int, int, int,
                                     void*, int>);
NFS_DIAGNOSTIC_CODE(0x00862c7c,
            nfs::audio::Relay_862aba<0x004b2ba0u, void*, int, int, int,
                                     void*, int>);
// 0x00862C85 -> 0x004C7F30: one word.
NFS_BIND_CODE(0x00862c85,
            nfs::audio::Relay_862aba<0x004c7f30u, unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862c85,
            nfs::audio::Relay_862aba<0x004c7f30u, unsigned, void*>);
// 0x00862C8E -> 0x004B2E10: three words.
NFS_BIND_CODE(0x00862c8e,
            nfs::audio::Relay_862aba<0x004b2e10u, unsigned, void*, int,
                                     int>);
NFS_DIAGNOSTIC_CODE(0x00862c8e,
            nfs::audio::Relay_862aba<0x004b2e10u, unsigned, void*, int,
                                     int>);
// 0x00862C97 -> 0x004BB1D0: two words.
NFS_BIND_CODE(0x00862c97,
            nfs::audio::Relay_862aba<0x004bb1d0u, unsigned, void*, int>);
NFS_DIAGNOSTIC_CODE(0x00862c97,
            nfs::audio::Relay_862aba<0x004bb1d0u, unsigned, void*, int>);
// 0x00862CA0 -> 0x004B2E40: two words.
NFS_BIND_CODE(0x00862ca0,
            nfs::audio::Relay_862aba<0x004b2e40u, unsigned, void*, int>);
NFS_DIAGNOSTIC_CODE(0x00862ca0,
            nfs::audio::Relay_862aba<0x004b2e40u, unsigned, void*, int>);
// 0x00862CA9 -> 0x004B2ED0: four words.
NFS_BIND_CODE(0x00862ca9,
            nfs::audio::Relay_862aba<0x004b2ed0u, unsigned, void*,
                                     const char*, unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862ca9,
            nfs::audio::Relay_862aba<0x004b2ed0u, unsigned, void*,
                                     const char*, unsigned, unsigned>);
// 0x00862CB2 -> 0x004B2F80: four words.
NFS_BIND_CODE(0x00862cb2,
            nfs::audio::Relay_862aba<0x004b2f80u, unsigned, void*, void*,
                                     unsigned, unsigned>);
NFS_DIAGNOSTIC_CODE(0x00862cb2,
            nfs::audio::Relay_862aba<0x004b2f80u, unsigned, void*, void*,
                                     unsigned, unsigned>);
// 0x00862CBB -> STREAM_cancelrequest 0x004C4690: two words.
NFS_BIND_CODE(0x00862cbb,
            nfs::audio::StreamRequestLifecycle::CancelEntry);
NFS_DIAGNOSTIC_CODE(0x00862cbb,
            nfs::audio::StreamRequestLifecycle::CancelEntry);
// 0x00862CC4 -> STREAM_kill 0x004C48C0: one word.
NFS_BIND_CODE(0x00862cc4,
            nfs::audio::Relay_862aba<0x004c48c0u, unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862cc4,
            nfs::audio::Relay_862aba<0x004c48c0u, unsigned, void*>);
// 0x00862CCD -> 0x004B3030: one word.
NFS_BIND_CODE(0x00862ccd,
            nfs::audio::Relay_862aba<0x004b3030u, void*, void*>);
NFS_DIAGNOSTIC_CODE(0x00862ccd,
            nfs::audio::Relay_862aba<0x004b3030u, void*, void*>);
// 0x00862CD6 -> STREAM_release 0x004BB220: two words.
NFS_BIND_CODE(0x00862cd6,
            nfs::audio::StreamRequestLifecycle::ReleaseEntry);
NFS_DIAGNOSTIC_CODE(0x00862cd6,
            nfs::audio::StreamRequestLifecycle::ReleaseEntry);
// 0x00862CDF -> 0x004B30E0: one word.
NFS_BIND_CODE(0x00862cdf,
            nfs::audio::Relay_862aba<0x004b30e0u, unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862cdf,
            nfs::audio::Relay_862aba<0x004b30e0u, unsigned, void*>);
// 0x00862CE8 -> 0x004B3100: one word.
NFS_BIND_CODE(0x00862ce8,
            nfs::audio::Relay_862aba<0x004b3100u, unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862ce8,
            nfs::audio::Relay_862aba<0x004b3100u, unsigned, void*>);
// 0x00862CF1 -> 0x004B3120: one word (the answer is al).
NFS_BIND_CODE(0x00862cf1,
            nfs::audio::Relay_862aba<0x004b3120u, unsigned, void*>);
NFS_DIAGNOSTIC_CODE(0x00862cf1,
            nfs::audio::Relay_862aba<0x004b3120u, unsigned, void*>);
// 0x00862CFA -> 0x004B3150: one word.
NFS_BIND_CODE(0x00862cfa,
            nfs::audio::Relay_862aba<0x004b3150u, int, void*>);
NFS_DIAGNOSTIC_CODE(0x00862cfa,
            nfs::audio::Relay_862aba<0x004b3150u, int, void*>);
// 0x00862D03 -> 0x004B3170: one word.
NFS_BIND_CODE(0x00862d03,
            nfs::audio::Relay_862aba<0x004b3170u, void*, void*>);
NFS_DIAGNOSTIC_CODE(0x00862d03,
            nfs::audio::Relay_862aba<0x004b3170u, void*, void*>);
// 0x00862D0C -> 0x004B3190: one word.
NFS_BIND_CODE(0x00862d0c,
            nfs::audio::Relay_862aba<0x004b3190u, void*, void*>);
NFS_DIAGNOSTIC_CODE(0x00862d0c,
            nfs::audio::Relay_862aba<0x004b3190u, void*, void*>);
