#pragma once

namespace nfs::runtime {
class LocaleCollation {
public:
    static int Collate(const char* left, const char* right);
    static int Compare(unsigned locale, unsigned flags, const char* left,
                       int leftCount, const char* right, int rightCount,
                       unsigned codePage);
private:
    static int CollateIncoming(const volatile unsigned* incoming);
    static unsigned long long Prepare(void* frame);
    static unsigned long long AfterLeft(void* frame);
    static int AfterRight(void* frame);
};
} // namespace nfs::runtime
