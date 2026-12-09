#pragma once

namespace nfs::file {
// Workers borrow an already locked descriptor. Public guarded transfers live
// on DescriptorRegistry; neither worker takes or releases its section.
class DescriptorIO {
public:
    static int ReadLocked(int descriptor, char* buffer, int count);
    static int WriteLocked(int descriptor, const char* buffer, unsigned count);
};
}  // namespace nfs::file
