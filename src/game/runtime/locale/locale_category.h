#pragma once

namespace nfs::runtime {
struct LocaleCategoryArguments;
struct LocaleCategoryScratch;

// Installs one category under the caller's locale lock. The category's
// installer owns its additional resources; a rejected install restores only
// the published name, category word and character code page, as native does.
class LocaleCategory final {
public:
    static char* Apply(int category, const char* requested);
    static int AcceptWithoutExtraResources();
private:
    static char* ApplyIncoming(const volatile LocaleCategoryArguments& input,
                               LocaleCategoryScratch& scratch);
    static char* Publish(const volatile LocaleCategoryArguments& input,
                         LocaleCategoryScratch& scratch, char* allocation);
    static void ConfigureCharacterPage(LocaleCategoryScratch& scratch);
    static bool PromoteCachedPage();
    static void ClassifyCharacterPage(LocaleCategoryScratch& scratch);
};
} // namespace nfs::runtime
