#pragma once

namespace nfs::str {
// Four big-endian bytes; control characters pad the remaining positions with
// spaces. A missing/initially blank value returns fallback instead.
unsigned ReadEscapedQuad(const char* text, unsigned fallback);

// Borrowed delimiter-separated text. Quoted fields admit spaces. Percent
// escapes are decoded while copying, without allocating or snapshotting text.
class EscapedFields {
public:
    EscapedFields(const char* text, int separator)
        : text_(text), separator_(separator) {}

    // A null destination counts. Counting and copying deliberately treat %%
    // differently. A found field requires positive capacity when copying;
    // fallback copying still writes its terminator for nonpositive capacity.
    int Read(int index, char* destination, int capacity,
             const char* fallback = nullptr) const;

private:
    struct Selection {
        const unsigned char* cursor;
        unsigned char minimum;
        unsigned char stop;
        int Count() const;
        int CopyTo(char* destination, int capacity) const;
    };
    Selection Select(int index) const;
    const char* text_;
    int separator_;
};
} // namespace nfs::str
