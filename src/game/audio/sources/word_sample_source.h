#pragma once

namespace nfs::audio {

// Borrows the descriptor and word cursor used by the voice mixer.
// This protocol service declares no descriptor layout or ownership.
class WordSampleSource final {
public:
    static void* Bind(void* descriptor, unsigned cursorWord);
    static unsigned Read(void* descriptor, unsigned count, unsigned unused,
                         void* buffer);
};

} // namespace nfs::audio
