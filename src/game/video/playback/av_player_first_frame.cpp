#include "core/hook.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/original.h"
#include "game/file/async/async_file.h"
#include "game/video/playback/av_player.h"
#include "game/video/playback/movie_stream.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::audio {
void StorePair_4b2e10(void* handle, int first, int second);
void NFS_THISCALL Advance_7f8286(void* self);
}
namespace nfs::frontend {
void* NFS_THISCALL Construct_7f8267(void* self);
}
namespace nfs::shape22 {
unsigned Report_7f823d(void* argument);
}
namespace nfs::sweep53 {
void* NFS_THISCALL MakeBuffer_7f831a(void* self, void* owner, void* sink);
void* NFS_THISCALL CopyState_7f9b8e(void* self, const void* source);
}
namespace nfs::video {
unsigned NFS_THISCALL EnsureThenForward_7f9ad3(void* self, unsigned value);
void* Allocate_7f7865(int size);
void* NFS_THISCALL StoreFour_7f9b6e(
    void* self, unsigned first, unsigned second, unsigned third, unsigned fourth);

// Native 7F7FCD holds ECX across callbacks but borrows its two original stack
// cells. The ordinary API supplies separate mutable homes for the same algorithm.
struct AvPlayerFirstFrameEntries {
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Read(
        AvPlayer* player, const volatile unsigned* actual) {
        volatile AvPlayer& fields = *player;
        using Bind = void*(void*, int, int, int);
        using Allocate = void*(int);
        audio::StorePair_4b2e10(fields.audioStream, 0x97, 0x33);
        audio::StorePair_4b2e10(fields.stream, 0x97, 0x33);

        // EBP-0x14..EBP-4: callback record, with the completion extent
        // sharing its fifth word. Only the first four words are copied.
        unsigned record[5];
        unsigned& extent = record[4];
        void* bank = fields.field_24;
        if (bank != nullptr) {
            file::AsyncFileService::TakeResult(reinterpret_cast<int>(bank),
                reinterpret_cast<unsigned*>(&player->field_20), &extent);
            const int bytes = std::bit_cast<int>(*static_cast<volatile unsigned*>(&extent));
            const int buffer = fields.field_20;
            void* const stream = fields.stream;
            fields.field_38 = CodeAt<Bind>(0x004b2f80u)(stream, buffer, bytes, 0);
        }
        bank = fields.field_2c;
        if (bank != nullptr) {
            file::AsyncFileService::TakeResult(reinterpret_cast<int>(bank),
                reinterpret_cast<unsigned*>(&player->field_28), &extent);
            const int bytes = std::bit_cast<int>(*static_cast<volatile unsigned*>(&extent));
            const int buffer = fields.field_28;
            void* const stream = fields.audioStream;
            fields.field_3c = CodeAt<Bind>(0x004b2f80u)(stream, buffer, bytes, 0);
        }
        if (fields.ownsAudioStream == 0u) fields.field_3c = fields.field_38;

        if (fields.field_1c == 0u) {
            void* buffer = CodeAt<Allocate>(0x007f788eu)(0x14);
            if (buffer != nullptr) {
                void* const sink = fields.field_3c;
                void* const stream = fields.audioStream;
                buffer = sweep53::MakeBuffer_7f831a(buffer, stream, sink);
            }
            fields.soundReader = buffer;
            // Native allocation failure has no added null guard here.
            fields.field_54 = static_cast<MovieStreamReader*>(buffer)->handle >= 0;
        } else {
            fields.field_54 = 0;
        }

        fields.decoder = nullptr;
        if (::nfs::video::LiveMovieMemoryHooks().allocation != 0u &&
            ::nfs::video::LiveMovieMemoryHooks().release != 0u) {
            const unsigned owner = actual[0];
            fields.callbackOwner = player;
            StoreFour_7f9b6e(record, reinterpret_cast<unsigned>(&player->callbackOwner),
                reinterpret_cast<unsigned>(&AvPlayer::FetchStreamCallback),
                reinterpret_cast<unsigned>(&AvPlayer::ReleaseStreamCallback), owner);
            void* sink = Allocate_7f7865(0x1c);
            if (sink != nullptr) sink = sweep53::CopyState_7f9b8e(sink, record);
            fields.decoder = sink;
        }
        fields.field_74 = std::bit_cast<int>(EnsureThenForward_7f9ad3(fields.decoder, 0));

        void* clock = reinterpret_cast<void*>(shape22::Report_7f823d(
            reinterpret_cast<void*>(0x18u)));
        if (clock != nullptr) clock = frontend::Construct_7f8267(clock);
        fields.clock = clock;
        audio::Advance_7f8286(clock);
        const int mark = *reinterpret_cast<const volatile int*>(
            static_cast<unsigned char*>(clock) + 8);
        auto* const reader = static_cast<MovieStreamReader*>(fields.soundReader);
        fields.field_4c = mark;
        const unsigned offset = actual[1];
        fields.field_50 = 0u;
        fields.field_58 = 0u;
        fields.elapsedOffset = offset;
        if (reader != nullptr) reader->ClearVoiceField();
        player->Unpause();
        return static_cast<unsigned>(fields.field_74);
    }
};

unsigned AvPlayer::GetFirstFrame(void* owner, unsigned elapsedOffsetBits) {
    volatile unsigned actual[2]{reinterpret_cast<unsigned>(owner), elapsedOffsetBits};
    return AvPlayerFirstFrameEntries::Read(this, actual);
}

__attribute__((naked)) unsigned NFS_THISCALL GetAvPlayerFirstFrame(
    AvPlayer*, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&AvPlayerFirstFrameEntries::Read));
}
}

NFS_BIND_CODE(0x007f7fcd, nfs::video::GetAvPlayerFirstFrame);
NFS_DIAGNOSTIC_CODE(0x007f7fcd, nfs::video::GetAvPlayerFirstFrame);
