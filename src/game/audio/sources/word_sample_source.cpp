#include "game/audio/sources/word_sample_source.h"
#include "core/field.h"
#include "core/hook.h"

namespace nfs::audio {
void* CopyBlock_819670(void* destination, const void* source, unsigned bytes);

namespace {
template<class T>
T& At(void* descriptor, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(descriptor) + offset);
}
} // namespace

// 0x0082444F. Copy may alias the descriptor, so advance the cursor read AFTER
// the callback, rather than a cursor captured for the source argument.
unsigned WordSampleSource::Read(void* descriptor, unsigned count, unsigned,
                                void* buffer) {
    CopyBlock_819670(
        buffer, reinterpret_cast<const void*>(At<unsigned>(descriptor, 0x1c)),
        count * 4u);
    At<unsigned>(descriptor, 0x1c) += count * 4u;
    return count;
}

// 0x0082447B. Preserve clear, handler publication, then cursor publication.
void* WordSampleSource::Bind(void* descriptor, unsigned cursorWord) {
    At<unsigned>(descriptor, 0x04) = 0;
    ::nfs::StoreWord<unsigned>(descriptor, 0x00, reinterpret_cast<unsigned>(&Read));
    At<unsigned>(descriptor, 0x1c) = cursorWord;
    return descriptor;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082444f, nfs::audio::WordSampleSource::Read);
NFS_DIAGNOSTIC_CODE(0x0082444f, nfs::audio::WordSampleSource::Read);
NFS_BIND_CODE(0x0082447b, nfs::audio::WordSampleSource::Bind);
NFS_DIAGNOSTIC_CODE(0x0082447b, nfs::audio::WordSampleSource::Bind);
