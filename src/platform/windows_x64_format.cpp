#if defined(_WIN32) && defined(__x86_64__)
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <limits>
#include <locale.h>
#include <corecrt_stdio_config.h>

extern "C" __declspec(dllimport) int __stdio_common_vsprintf(unsigned long long options, char* buffer,
                                                             std::size_t capacity, const char* format,
                                                             _locale_t locale, std::va_list arguments);

namespace {
// UCRT formats only the byte buffer. FILE ownership and output remain with
// the MSVCRT used by the module's fopen/fwrite callers.
constexpr unsigned long long c99Formatting =
    _CRT_INTERNAL_PRINTF_STANDARD_SNPRINTF_BEHAVIOR | _CRT_INTERNAL_PRINTF_STANDARD_ROUNDING;
int Format(char* buffer, std::size_t capacity, const char* format, std::va_list arguments) {
    return __stdio_common_vsprintf(c99Formatting, buffer, capacity, format, nullptr, arguments);
}

int WriteFormatted(std::FILE* stream, const char* format, std::va_list arguments) {
    char local[1024];
    std::va_list copy;
    va_copy(copy, arguments);
    const int length = Format(local, sizeof(local), format, copy);
    va_end(copy);
    if (length < 0)
        return -1;
    char* bytes = local;
    if (static_cast<std::size_t>(length) >= sizeof(local)) {
        bytes = static_cast<char*>(std::malloc(static_cast<std::size_t>(length) + 1));
        if (!bytes) {
            errno = ENOMEM;
            return -1;
        }
        va_copy(copy, arguments);
        const int written = Format(bytes, static_cast<std::size_t>(length) + 1, format, copy);
        va_end(copy);
        if (written != length) {
            std::free(bytes);
            return -1;
        }
    }
    const std::size_t written = std::fwrite(bytes, 1, static_cast<std::size_t>(length), stream);
    if (bytes != local)
        std::free(bytes);
    return written == static_cast<std::size_t>(length) ? length : -1;
}
} // namespace

// These four symbols are the MinGW formatting entries used by the native
// HUD and diagnostics. Their old FILE* never crosses into UCRT.
extern "C" {
int __mingw_vsnprintf(char* buffer, std::size_t capacity, const char* format, std::va_list arguments) {
    return Format(buffer, capacity, format, arguments);
}
int __mingw_snprintf(char* buffer, std::size_t capacity, const char* format, ...) {
    std::va_list arguments;
    va_start(arguments, format);
    const int result = Format(buffer, capacity, format, arguments);
    va_end(arguments);
    return result;
}
int __mingw_sprintf(char* buffer, const char* format, ...) {
    std::va_list arguments;
    va_start(arguments, format);
    const int result = Format(buffer, std::numeric_limits<std::size_t>::max(), format, arguments);
    va_end(arguments);
    return result;
}
int __mingw_fprintf(std::FILE* stream, const char* format, ...) {
    std::va_list arguments;
    va_start(arguments, format);
    const int result = WriteFormatted(stream, format, arguments);
    va_end(arguments);
    return result;
}
}
#endif
