#include "game/audio/formats/audio_parameter_record.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008c27a4.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void Break_862d24();
}  // namespace nfs::frontend

// CopyState and MakeBuffer, EA library unit 14.

namespace nfs::audio {
int LibraryUp_81b92f();
unsigned VoiceBlock_81d535(int voice, int which);
int Forward_81e5ff(int first, int second, int third);
int Forward_81e618(int first, int second, int third, int fourth, int fifth,
                   int sixth);
}  // namespace nfs::audio

namespace nfs::sweep53 {
namespace {
inline int VoiceBlockSize(int voice, int which) {
    return static_cast<int>(::nfs::audio::VoiceBlock_81d535(voice, which));
}
inline void* BuildStream(void* owner, void* format, int channels, int depth,
                         void* memory, int size) {
    return reinterpret_cast<void*>(::nfs::audio::Forward_81e618(
        reinterpret_cast<int>(owner), reinterpret_cast<int>(format), channels,
        depth, reinterpret_cast<int>(memory), size));
}
inline void* AttachStream(void* stream, int slot, void* sink) {
    return reinterpret_cast<void*>(::nfs::audio::Forward_81e5ff(
        reinterpret_cast<int>(stream), slot, reinterpret_cast<int>(sink)));
}

}  // namespace
}  // namespace nfs::sweep53

// Sweep 53: the CRT-and-media band, 0x007E0000..0x00800000.
//
// What lives here is the tail of the Microsoft runtime the game was linked
// against (string compares, a CRC, the cpuid probe, the decimal formatter that
// printf leans on), the file-cache layer that sits on top of CreateFileA, and
// the video/audio streaming code. The three kinds do not mix, so the file is
// laid out in that order.
//
// Three rules shaped which bodies could be taken at all:
//
//   * A function whose callee expects an argument in a register no C++ calling
//     convention carries is not takeable. MSVC 7.1 did that here more than
//     anywhere else in the image: 0x007edd78 reads its path in eax, 0x007eed65
//     the same, 0x007f0a70 the same, 0x007ed545 takes its object in esi,
//     0x007ed83c an out-parameter in ebx. Every caller of those was dropped;
//     the list is in the batch report.
//   * Fills and copies are written either as a call into the game's own
//     zeroing helpers (0x007f0df9, 0x007f0fe0, 0x007f0e0f) or as inline
//     `rep stos`. A plain C loop turns into memset at -O3 and the original makes
//     no call there.
//   * Every literal address is the one the original names. Where the loop over
//     a fixed-size table would let the compiler fold the base into a run of
//     absolute addresses, the base goes through ::nfs::Opaque first.

namespace nfs::sweep53 {
namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

template <typename T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline char* Bytes(void* base, unsigned offset) {
    return static_cast<char*>(base) + offset;
}

// `rep movsd` of whole dwords, then the odd tail — the original's own shape.
inline void CopyDwords(void* dst, const void* src, unsigned dwords) {
    __asm__ volatile("rep movsl"
                     : "+D"(dst), "+S"(src), "+c"(dwords)
                     :
                     : "memory");
}

}  // namespace
}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// The streaming layer's small members: constructors, the fixed table of
// pending requests, the free-list of nodes, and the two-state acknowledgement.
// Everything here is thiscall; the `ret` operand of each is quoted above it.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {
// 0x007f9b8e, ret 4. Four words of state copied over the block at +8; the
// stores that go there first are overwritten by the copy and are kept only
// because the original's bytes have them.
void* NFS_THISCALL CopyState_7f9b8e(void* self, const void* source) {
    auto* const state = static_cast<::nfs::frontend::Class_008C27A4*>(self);
    state->field_0 = NFS_AT(rdata_008C279C, 0x8);
    state->field_14 = 2u;
    state->field_8 = 0u;
    state->field_c = 0u;
    state->field_10 = 0u;
    CopyDwords(Bytes(self, 8u), source, 4u);
    state->field_18 = 0u;
    state->field_4 = 0u;
    return self;
}

}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// Four openers of the same 0x300-byte reader object, the capture-device probe
// that fills its two name fields, and the audio buffer head.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {
// 0x007f831a, ret 8. The audio buffer head. Nothing is built when the device
// is absent: 0x0081b92f answers in al, and the failing arm reports through
// 0x00862d24 and hands back `this` untouched. `add esp,0x44` is 17 words --
// 1 + 2 + 5 + 6 + 3 -- so all five calls below are cdecl.
void* NFS_THISCALL MakeBuffer_7f831a(void* self, void* owner, void* sink) {
    using ReportFn = void(void);
    using AllocFn = void*(const char*, int, int, int, int);

    if (!::nfs::audio::LibraryUp_81b92f()) {
        ::nfs::Named<ReportFn>(&::nfs::frontend::Break_862d24)();
        return self;
    }

    ::nfs::StoreWord(self, 0x10u, -1);
    ::nfs::StoreWord(self, 4u, 0u);
    ::nfs::StoreWord(self, 0xcu, -1);

    unsigned char format[0x18];
    ::nfs::audio::AudioParameterRecord::Reset(format);
    const int size = VoiceBlockSize(1, 0x1e);

    void* const memory = (*::nfs::video::MovieAllocationHook<AllocFn>())(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C2714)),  // "AV::audiobuff"
        size, 0, 0, static_cast<int>(::nfs::video::MovieMemoryHookState().context));
    At<void*>(self, 4u) = memory;

    void* const stream =
        BuildStream(owner, format, 1, 0x1e, memory, size);
    At<void*>(self, 0xcu) = stream;

    void* const attached = AttachStream(stream, -1, sink);
    At<float>(self, 0u) = 1.0f;
    At<void*>(self, 0x10u) = attached;
    return self;
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f9b8e, nfs::sweep53::CopyState_7f9b8e);
NFS_DIAGNOSTIC_CODE(0x007f9b8e, nfs::sweep53::CopyState_7f9b8e);
NFS_BIND_CODE(0x007f831a, nfs::sweep53::MakeBuffer_7f831a);
NFS_DIAGNOSTIC_CODE(0x007f831a, nfs::sweep53::MakeBuffer_7f831a);
