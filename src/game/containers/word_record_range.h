#pragma once

namespace nfs::containers {
struct __attribute__((may_alias)) WordRecordFillArguments {
    unsigned volatile first;
    unsigned volatile last;
    unsigned volatile value;
};
static_assert(sizeof(WordRecordFillArguments) == 12);
struct WordRecordRangeEntries;
// Fixed-width raw records. Records move in the requested direction; words
// within a record are always loaded and published from first to last.
template <unsigned Words>
class WordRecordRange {
public:
    static_assert(Words == 7 || Words == 8 || Words == 10 || Words == 11 ||
                  Words == 12);
    static constexpr unsigned kRecordBytes = Words * 4u;

    static unsigned char* Fill(unsigned char* first, unsigned char* last,
                               const void* value);
    static unsigned* CopyForward(unsigned* first, unsigned* last,
                                  unsigned* destination);
    static unsigned char* MoveBackward(unsigned char* first, unsigned char* last,
                                       unsigned char* destinationEnd);
private:
    friend struct WordRecordRangeEntries;
    static unsigned char* FillIncoming(volatile WordRecordFillArguments* incoming);
};
struct WordRecordRangeEntries {
    static unsigned char* Fill7(void* first, void* last, const void* value);
    static unsigned char* Fill8(void* first, void* last, const void* value);
};
}  // namespace nfs::containers
