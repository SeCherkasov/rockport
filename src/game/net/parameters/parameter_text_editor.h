#pragma once

namespace nfs::net {

// In-place edits borrow the text, lookup name and replacement spelling.
class ParameterTextEditor {
public:
    // Remember any byte; only a newline enables separator publication.
    static unsigned char SetSeparator(char separator)
        __attribute__((force_align_arg_pointer));
    // Cut back to the final control byte, retaining a line feed when found.
    static int TrimLastControl(char* end, char* start)
        __attribute__((force_align_arg_pointer, noipa));
    // Publish the enabled separator and terminator, returning cursor-start.
    static int Finish(char* cursor, char* start, int separate);
    __attribute__((naked)) static int TrimLastControlEntry();
    __attribute__((naked)) static int FinishEntry(char* start, int separate);
    // Append a signed decimal value and publish the current entry separator.
    static int PutInteger(char* text, int capacity, const char* name, int value)
        __attribute__((force_align_arg_pointer,
                       optimize("no-tree-loop-distribute-patterns")));
    // Append the accepted decimal spelling with up to four fractional digits.
    static int PutFloat(char* text, int capacity, const char* name, float value)
        __attribute__((force_align_arg_pointer,
                       optimize("no-tree-loop-distribute-patterns")));
    // Fold header/body control runs in place; returns the stopped read cursor.
    static char* FoldControlRuns(char* text, char lineEnd);
    static int Remove(char* text, const char* name)
        __attribute__((optimize("no-tree-loop-distribute-patterns")));
    static int Rename(char* text, int capacity, const char* name,
                      const char* replacement)
        __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")));
private:
    static int FinishIncoming(char* cursor, volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
};

}  // namespace nfs::net
