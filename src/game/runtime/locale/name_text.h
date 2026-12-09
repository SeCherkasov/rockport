#pragma once

namespace nfs::runtime {
struct LocaleNameCompareArguments;
struct LocaleNameCompareScratch;
struct LocaleNameTextArguments;
struct LocaleNameTextScratch;

// Text rules used by locale-name resolution and its case-blind name callers.
class LocaleNameText final {
public:
    static int ComparePrefix(const char* left, const char* right, unsigned count);
    // No validation/prefix skipping: every non-NUL signed byte is folded in.
    static int ParseIdentifier(const char* text);
    static int LeadingLetters(const char* text);
    // Native preference predicate: zero for the ten listed locale identifiers.
    static int IsCountryCandidate(unsigned short locale);
private:
    static int CompareIncoming(volatile LocaleNameCompareScratch&,
                              volatile LocaleNameCompareArguments&);
    static int ParseIncoming(volatile LocaleNameTextScratch&, volatile LocaleNameTextArguments&);
    static int LeadingIncoming(volatile LocaleNameTextScratch&, volatile LocaleNameTextArguments&);
};
} // namespace nfs::runtime
