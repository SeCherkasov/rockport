#include "game/file/async/async_file.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

namespace nfs::input {
void* Fill_7f0fe0(void* block, int value, unsigned size);;
using Fill_7f0fe0Fn = void*(void* block, int value, unsigned size);;
}  // namespace nfs::input

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* CreateStreamManager_4b2ba0(int count, int buffers, int channels, void* block, int size);
}  // namespace nfs::audio
namespace nfs::frontend {
void Break_862d24();
}  // namespace nfs::frontend
namespace nfs::input {
}  // namespace nfs::input



// MakeStreamBuffer, EA library unit 14.

namespace nfs::audio {
void StorePair_4b2e10(void* handle, int first, int second);
void StoreEntry_4b2da0(void* handle, int index, int first, int second,
                       int third);
void* EntryAt_4b2e80(void* handle, int index);
int LibraryUp_81b92f();
}  // namespace nfs::audio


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

}  // namespace
}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// The file layer: search paths, the device a path belongs to, the name cache,
// and the two wrappers over FindFirstFile/FindNextFile.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {
namespace {using FillFn = void* (void*, int, unsigned);

}  // namespace

}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// The A/V stream buffer.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {

// 0x007f78e6, ret 0x28 -- ten arguments on the stack and `this` in ecx. The
// object is 0x94 bytes and is cleared through 0x007f0fe0 before anything is
// written, so every field this function does not name is zero.
//
// Two shapes are built, chosen by the fifth argument. Non-zero means a pair
// of buffers -- "AV::VideoStreamBuffer" and "AV::AudioStreamBuffer", two
// channels apiece -- and the byte at +0x14 is set. Zero means one buffer with
// three channels, the audio slot at +8 stays null, and the second handle is
// taken from the first with 0x004b2e80 instead of being made.
//
// Both shapes then branch a second time on the ninth argument, which lands in
// +0x18: one takes 0x00862731, zero takes 0x004b2ed0, and anything else takes
// 0x004b2f80. The pair shape fills +0x38 and +0x3c; the single shape fills
// only +0x38.
//
// The tenth argument reaches +0x1c only when the sound library is up; when
// 0x0081b92f answers zero in al the field is forced to one instead. That
// field is read once more, as the sign of the last 0x004b2da0 entry.
//
// Nothing here answers: all five callers put `esi` into eax themselves right
// after the call.
void NFS_THISCALL MakeStreamBuffer_7f78e6(void* self, int a1, int a2, int a3,
                                          int a4, int a5, int a6, int a7,
                                          int a8, int a9, int a10) {
    using FillFn = void(void*, int, unsigned);
    using AllocFn = void*(const char*, int, int, int, int);
    using ReportFn = void(void);
    using MakeChannelsFn = void*(int, int, int, void*, int);
    using BindFn = int(void*, int, int, int);

    const int state = (static_cast<unsigned char>(
                           ::nfs::audio::LibraryUp_81b92f()) == 0)
                          ? 1
                          : a10;

    ::nfs::Named<::nfs::input::Fill_7f0fe0Fn>(&::nfs::input::Fill_7f0fe0)(self, 0, 0x94u);

    At<int>(self, 0x18u) = a9;
    At<int>(self, 0xcu) = a1;
    At<int>(self, 0x1cu) = state;
    At<int>(self, 0x20u) = 0;
    At<int>(self, 0x28u) = 0;
    At<int>(self, 0x24u) = 0;
    At<int>(self, 0x2cu) = 0;
    At<int>(self, 0x44u) = 0;
    At<int>(self, 0x5cu) = 0;
    At<int>(self, 0x64u) = 0;
    At<int>(self, 0u) = 0;
    At<int>(self, 0x70u) = 0;
    At<int>(self, 0x74u) = 0;
    At<int>(self, 0x10u) = a5;
    At<int>(self, 0x90u) = 0;

    // No allocator and no releaser means no device at all.
    if (::nfs::video::MovieMemoryHookState().allocation == 0 || ::nfs::video::MovieMemoryHookState().release == 0) {
        ::nfs::Named<ReportFn>(&::nfs::frontend::Break_862d24)();
        return;
    }

    const int tag = static_cast<int>(::nfs::video::MovieMemoryHookState().context);

    if (a5 != 0) {
        At<unsigned char>(self, 0x14u) = 1u;

        void* const video = (*::nfs::video::MovieAllocationHook<AllocFn>())(
            reinterpret_cast<const char*>(NFS_AT(rdata_008C26FC)),  // "AV::VideoStreamBuffer"
            a3, 0, 0, tag);
        At<void*>(self, 4u) = video;
        void* const audio = (*::nfs::video::MovieAllocationHook<AllocFn>())(
            reinterpret_cast<const char*>(NFS_AT(rdata_008C26E4)),  // "AV::AudioStreamBuffer"
            a7, 0, 0, tag);
        At<void*>(self, 8u) = audio;

        void* const first =
            // Ours now (CreateStreamManager_4b2ba0) -- CodeAt, not OriginalAt.
            ::nfs::Named<MakeChannelsFn>(&::nfs::audio::CreateStreamManager_4b2ba0)(2, 2, 1, video, a3);
        At<void*>(self, 0x30u) = first;
        void* const second =
            // Ours now (CreateStreamManager_4b2ba0) -- CodeAt, not OriginalAt.
            ::nfs::Named<MakeChannelsFn>(&::nfs::audio::CreateStreamManager_4b2ba0)(2, 2, 1, audio, a7);
        At<void*>(self, 0x34u) = second;

        ::nfs::audio::StorePair_4b2e10(second, 0x98, 0x34);
        ::nfs::audio::StorePair_4b2e10(first, 0x98, 0x34);

        ::nfs::audio::StoreEntry_4b2da0(first, 1, 0xff, 0x4d, 1);
        ::nfs::audio::StoreEntry_4b2da0(first, 2, 0, 0, -2);
        ::nfs::audio::StoreEntry_4b2da0(second, 1, 0xffff, 0x4353,
                                        state != 0 ? -1 : 1);
        ::nfs::audio::StoreEntry_4b2da0(second, 2, 0, 0, -2);

        if (a9 == 1) {
            At<int>(self, 0x2cu) =
                static_cast<int>(::nfs::file::AsyncFileService::QueueOpen(
                    reinterpret_cast<const char*>(a5), static_cast<unsigned>(tag)));
            At<int>(self, 0x24u) =
                static_cast<int>(::nfs::file::AsyncFileService::QueueOpen(
                    reinterpret_cast<const char*>(a1), static_cast<unsigned>(tag)));
            return;
        }
        if (a9 == 0) {
            At<int>(self, 0x3cu) =
                ::nfs::CodeAt<BindFn>(0x004b2ed0u)(second, a5, a8, 0);
            At<int>(self, 0x38u) =
                ::nfs::CodeAt<BindFn>(0x004b2ed0u)(first, a1, a4, 0);
            return;
        }
        At<int>(self, 0x38u) = ::nfs::CodeAt<BindFn>(0x004b2f80u)(
            first, At<int>(self, 0xcu), a2, 0);
        At<int>(self, 0x3cu) = ::nfs::CodeAt<BindFn>(0x004b2f80u)(
            second, At<int>(self, 0x10u), a6, 0);
        return;
    }

    At<unsigned char>(self, 0x14u) = 0u;

    void* const video = (*::nfs::video::MovieAllocationHook<AllocFn>())(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C26FC)),  // "AV::VideoStreamBuffer"
        a3, 0, 0, tag);
    At<void*>(self, 4u) = video;
    At<int>(self, 8u) = 0;

    void* const first =
        // Ours now (CreateStreamManager_4b2ba0) -- CodeAt, not OriginalAt.
        ::nfs::Named<MakeChannelsFn>(&::nfs::audio::CreateStreamManager_4b2ba0)(2, 3, 2, video, a3);
    At<void*>(self, 0x30u) = first;
    void* const second = ::nfs::audio::EntryAt_4b2e80(first, 2);
    At<void*>(self, 0x34u) = second;

    ::nfs::audio::StorePair_4b2e10(second, 0x98, 0x34);
    ::nfs::audio::StorePair_4b2e10(first, 0x98, 0x34);

    ::nfs::audio::StoreEntry_4b2da0(first, 1, 0xff, 0x4d, 1);
    ::nfs::audio::StoreEntry_4b2da0(first, 3, 0, 0, -2);
    ::nfs::audio::StoreEntry_4b2da0(first, 2, 0xffff, 0x4353,
                                    state != 0 ? -1 : 2);

    if (a9 == 1) {
        At<int>(self, 0x24u) = static_cast<int>(::nfs::file::AsyncFileService::QueueOpen(
            reinterpret_cast<const char*>(a1), static_cast<unsigned>(tag)));
        return;
    }
    if (a9 == 0) {
        At<int>(self, 0x38u) =
            ::nfs::CodeAt<BindFn>(0x004b2ed0u)(first, a1, a4, 0);
        return;
    }
    At<int>(self, 0x38u) = ::nfs::CodeAt<BindFn>(0x004b2f80u)(
        first, At<int>(self, 0xcu), a2, 0);
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f78e6, nfs::sweep53::MakeStreamBuffer_7f78e6);
NFS_DIAGNOSTIC_CODE(0x007f78e6, nfs::sweep53::MakeStreamBuffer_7f78e6);
