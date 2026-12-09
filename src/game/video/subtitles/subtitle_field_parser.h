#pragma once

namespace nfs::video {
// Mutable field transactions shared by the movie subtitle table.
class SubtitleFieldParser final {
public:
    static int CompareFolded(const char* keyword, const char* text);
    static int ParseJustification(char* text, unsigned length);
    static unsigned ParseNumber(char** cursor, unsigned* remaining, int* value);

    // Native register entries; only these fronts know the physical frames.
    static int CompareEntry(const char* text);
    static int JustificationEntry(unsigned length);
    static unsigned NumberEntry(int* value);
private:
    static unsigned long long CompareIncoming(const char* keyword,
        volatile unsigned* frame, unsigned savedEbx, unsigned savedEsi);
    static unsigned long long JustificationIncoming(char* text,
        volatile unsigned* frame, unsigned savedEsi, unsigned savedEdi);
    static unsigned long long NumberIncoming(char** cursor, unsigned* remaining,
        volatile unsigned* frame, unsigned savedEdi);
};
} // namespace nfs::video
