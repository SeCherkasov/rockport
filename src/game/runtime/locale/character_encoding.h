#pragma once
namespace nfs::runtime {
// Classification and case mapping against an explicitly borrowed locale.
// Results preserve the classification mask and packed two-byte character code.
class LocaleCharacterEncoding final {
public:
    static int ToLower(void* locale, int character);
    static int ToUpper(void* locale, int character);
    static int ClassifySingleByte(void* locale, int character, int mask);
    static int ClassifyMultibyte(void* locale, int character, int mask);
    static int ClassifyCurrent(int character, int mask);
    static int LowerIncoming(volatile unsigned* words);
    static int UpperIncoming(volatile unsigned* words);
    static int ClassifySingleIncoming(volatile unsigned* words);
    static int ClassifyMultibyteIncoming(volatile unsigned* words);
private:
    static int ClassifyCurrentIncoming(const volatile int* words);
    static int MapCase(volatile unsigned* words, unsigned flags, int mask,
                       int first, int last, int adjustment);
};
} // namespace nfs::runtime
