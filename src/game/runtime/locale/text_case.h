#pragma once

namespace nfs::runtime {
class LocaleTextCase {
public:
    // In-place byte casing using the calling thread's current locale.
    static char* Lowercase(char* text);
private:
    static unsigned long long Prepare(void* frame);
    static char* Finish(void* frame);
};
} // namespace nfs::runtime
