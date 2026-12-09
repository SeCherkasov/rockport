#pragma once
namespace nfs::runtime {
struct LocaleTextOutputArguments;
// Locale-category composition and bounded text output.
class LocaleCategoryText final {
public:
    // Builds LC_ALL text from five category records; caller owns lock12.
    static char* Compose();
    // Copies non-terminating bytes while room remains. Both output cells and
    // the native source argument can overlap the text being copied.
    static void AppendBounded(const char* text, char** cursor, unsigned* remaining);
private:
    static void AppendIncoming(volatile LocaleTextOutputArguments& arguments);
    static bool EnsureBuffer();
    static void AppendCategory(unsigned category);
    static bool AdjacentCategoriesMatch(unsigned category);
};
} // namespace nfs::runtime
