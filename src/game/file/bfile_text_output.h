#pragma once

namespace nfs::file {
struct BFile;

// Formatted BFile output and its file-listing record, sharing the native
// fixed-size scratch allocation and the console fallback for a null file.
class BFileTextOutput {
public:
    static int Print(BFile* file, const char* format, ...);
    static int PrintListing(const char* name, const char* location, int size);

    // Borrow original S4/S8 and the variable argument bytes at original S12.
    static int PrintArguments(volatile unsigned* incoming);
};
}  // namespace nfs::file
