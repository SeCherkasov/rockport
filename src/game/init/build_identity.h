#pragma once

namespace nfs::init {

enum class BuildRegion : unsigned {
    America = 0, Europe = 1, Korea = 2, Japan = 3, ChinaTraditional = 4,
    EuropeEnglish = 5, EuropeFrench = 6, EuropeGerman = 7,
    EuropeItalian = 8, EuropeSpanish = 9, China = 11, Thailand = 12
};

// Startup build metadata. Every query samples the original runtime region;
// strings remain the original data labels, and unknown region words are valid.
class BuildIdentity {
public:
    static unsigned ReadRegion();
    static unsigned char BlackEditionFlag();
    static bool ShowLanguageSelection();
    static unsigned HasRegion();
    // These two native predicates replace AL only. Consumers of the logical
    // answer must inspect the low byte rather than the full register word.
    static unsigned NorthAmericaReply();
    static unsigned EastAsiaReply();
    static unsigned IsNorthAmericaWord();
    static const char* RegionName();
    static const char* RegionCode();
    static const char* SkuName();
    static const char* ProductName();
    static const char* SlusCode();
    // These strings identify the game on the wire, including on Linux.
    static const char* OnlineProductName();
    static const char* OnlinePlatformName();
    static const char* OnlineReleaseYear();
    static char* ComposeExecutableName(char* destination);
    // Native entry consumes one argument; existing cdecl callers may leave
    // additional words pending. None of those words is interpreted as a size.
    static char* WriteVersion(char* destination, ...);
    static char* WriteVersionWithChangelist(char* destination);

private:
    static char* FormatVersion(const volatile unsigned* actualDestination);
    static char* FormatVersionWithChangelist(const volatile unsigned* actualDestination);
};
}  // namespace nfs::init
