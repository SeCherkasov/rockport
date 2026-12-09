#include "game/audio/device/audio_library_mutex.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "game/audio/voices/stream_voice_pool.h"
#include "game/video/playback/movie_stream.h"
#include "game/video/playback/av_player.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int SetSigned20_81cd74(int handle, int value);
}

namespace nfs::video {
void MovieAllocator::Release(void* block) {
    using Release = void(void*);
    Release* const hook =
        reinterpret_cast<Release*>(::nfs::video::LiveMovieMemoryHooks().release);
    hook(block);
}

void* MovieAllocator::DeleteBlock(void* block, unsigned flags) {
    if ((flags & 1u) != 0u) Release(block);
    return block;
}

// The +0x10 handle is reread after locking; the setter's full reply survives unlock.
int MovieStreamReader::ClearVoiceField() {
    if (voiceHandle == -1) return 0;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int reply = audio::SetSigned20_81cd74(voiceHandle, 0);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return reply;
}

int NFS_THISCALL ClearMovieStreamVoiceField(MovieStreamReader* reader) {
    return reader->ClearVoiceField();
}

void MovieStreamReader::Close() {
    if (buffer == nullptr) return;
    audio::StreamVoicePool::Close(handle);
    // Closing the handle may replace the buffer and the allocator hook.
    MovieAllocator::Release(buffer);
    buffer = nullptr;
}

MovieStreamReader* MovieStreamReader::Delete(unsigned flags) {
    return DeleteArgument(*reinterpret_cast<const volatile unsigned char*>(&flags));
}

MovieStreamReader* MovieStreamReader::DeleteArgument(
    const volatile unsigned char& flags) {
    Close();
    if ((flags & 1u) != 0u) MovieAllocator::Release(this);
    return this;
}

struct MovieStreamReaderEntries {
    __attribute__((noipa)) static MovieStreamReader* Delete(
        MovieStreamReader* reader, const volatile unsigned char& flags) {
        return reader->DeleteArgument(flags);
    }
};

// Native flags are tested in the caller's original cell only after Close.
__attribute__((naked)) void* NFS_THISCALL DeleteMovieStreamReader(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&MovieStreamReaderEntries::Delete));
}

void NFS_THISCALL CloseMovieStreamReader(void* reader) {
    static_cast<MovieStreamReader*>(reader)->Close();
}

void* NFS_THISCALL DeleteMovieBlock(void* block, unsigned flags) {
    return MovieAllocator::DeleteBlock(block, flags);
}

int AvPlayer::FetchStreamCallback(void* context, void** holder, void** entry) {
    return static_cast<AvPlayer*>(*holder)->FetchStreamEntry(context, entry);
}

void AvPlayer::ReleaseStreamCallback(void*, void** holder, void** entry) {
    static_cast<AvPlayer*>(*holder)->ReleaseStreamEntry(entry);
}
}

NFS_BIND_CODE(0x007f7d8e, nfs::video::AvPlayer::FetchStreamCallback);
NFS_DIAGNOSTIC_CODE(0x007f7d8e, nfs::video::AvPlayer::FetchStreamCallback);
NFS_BIND_CODE(0x007f7db9, nfs::video::AvPlayer::ReleaseStreamCallback);
NFS_DIAGNOSTIC_CODE(0x007f7db9, nfs::video::AvPlayer::ReleaseStreamCallback);
NFS_BIND_CODE(0x007f825d, nfs::video::MovieAllocator::Release);
NFS_DIAGNOSTIC_CODE(0x007f825d, nfs::video::MovieAllocator::Release);
NFS_BIND_CODE(0x007f839f, nfs::video::CloseMovieStreamReader);
NFS_DIAGNOSTIC_CODE(0x007f839f, nfs::video::CloseMovieStreamReader);
NFS_BIND_CODE(0x007f82d2, nfs::video::DeleteMovieStreamReader);
NFS_DIAGNOSTIC_CODE(0x007f82d2, nfs::video::DeleteMovieStreamReader);
NFS_BIND_CODE(0x007f82f2, nfs::video::DeleteMovieBlock);
NFS_DIAGNOSTIC_CODE(0x007f82f2, nfs::video::DeleteMovieBlock);

NFS_BIND_CODE(0x007f83f1, nfs::video::ClearMovieStreamVoiceField);
NFS_DIAGNOSTIC_CODE(0x007f83f1, nfs::video::ClearMovieStreamVoiceField);
