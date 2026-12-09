#pragma once
#include "game/runtime/locale/name_record.h"

namespace nfs::runtime {
struct LocaleExpansionArguments;
struct LocaleExpansionScratch;
struct LocaleNameParseArguments;
struct LocaleNameComposeArguments;

// Locale names own three bounded fields: language40, country40 and page10.
// Expansion also maintains the process cache and optionally copies its IDs.
class LocaleName final {
public:
    static const char* Expand(const char* requested, char* answer,
                              void* identity, void* codePage);
    static int Parse(LocaleNameRecord* record, const char* text);
    static void Compose(char* answer, const LocaleNameRecord* record);
private:
    static const char* ExpandIncoming(const volatile LocaleExpansionArguments&,
                                       LocaleExpansionScratch&);
    static const char* PublishExpansion(const volatile LocaleExpansionArguments&);
    static const char* WriteInvariant(const volatile LocaleExpansionArguments&);
    static bool ResolveAndCache(const volatile LocaleExpansionArguments&,
                                 LocaleExpansionScratch&);
    static int ParseIncoming(volatile LocaleNameParseArguments&);
    static void ComposeIncoming(const volatile LocaleNameComposeArguments&);
};
} // namespace nfs::runtime
