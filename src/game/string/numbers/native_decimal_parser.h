#pragma once
namespace nfs::str::numbers {
// Locale and errno remain borrowed runtime services. Null classification hooks
// select the original C locale; a null range hook publishes host ERANGE.
struct DecimalRuntime {
    void* context = nullptr;
    bool (*whitespace)(void*, unsigned char) = nullptr;
    bool (*digit)(void*, unsigned char) = nullptr;
    char point = '.';
    void (*rangeError)(void*) = nullptr;
};
bool DecimalWhitespace(const DecimalRuntime&, unsigned char);
double ParseDecimalDouble(const char*, const char** stopped,
                          const DecimalRuntime& = {});
}
