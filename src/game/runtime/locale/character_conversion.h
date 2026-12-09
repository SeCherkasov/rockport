#pragma once

namespace nfs::runtime {
// One-character conversions preserve the game's byte encoding and error state.
class CharacterConversion final {
public:
    static int ToWide(unsigned short* destination, const char* source, unsigned length);
    static int ToNarrow(char* destination, unsigned short character);
    static int ToWideWithLocale(void* locale, unsigned short* destination,
                                const char* source, unsigned length);
    static int ToNarrowWithLocale(void* locale, char* destination,
                                  unsigned short character);

private:
    // Compatibility fronts borrow original argument cells across callbacks.
    static int WideIncoming(volatile unsigned* words);
    static int NarrowIncoming(volatile unsigned* words);
    static int WideLocaleIncoming(volatile unsigned* words);
    static int NarrowLocaleIncoming(volatile unsigned* words);
};
} // namespace nfs::runtime
