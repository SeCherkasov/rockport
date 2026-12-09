#pragma once

namespace nfs::runtime {
// Resolves explicit pages and runtime/system selectors before table publication.
class CodePageSelection final {
public:
    static unsigned Resolve(unsigned selection);
    static unsigned Language(unsigned codePage);
    static int DefaultForLocale(unsigned long locale);
private:
    static int ReadDefault(char* buffer, unsigned long locale);
};
} // namespace nfs::runtime
