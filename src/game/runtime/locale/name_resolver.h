#pragma once
#include "core/original.h"
#include "game/runtime/locale/name_record.h"
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) LocaleNameAlias {
    const char* name;
    char replacement[4];
};
static_assert(offsetof(LocaleNameAlias, replacement) == 4);
static_assert(sizeof(LocaleNameAlias) == 8);
struct LocaleResolutionArguments;
struct LocaleAliasArguments;
struct LocaleUsabilityArguments;
struct LocaleTableArguments;
struct LocaleCandidateScratch;

// Resolves language/country/code-page names through the shared enumeration state.
// Returned identifiers and canonical names are borrowed caller destinations.
class LocaleNameResolver final {
public:
    static int Resolve(LocaleNameRecord*, unsigned short*, LocaleNameRecord*);
    static int RewriteAlias(const LocaleNameAlias*, int, const char* volatile*);
    static void EnumerateLanguageAndCountry();
    static int NFS_STDCALL AcceptLanguageAndCountry(char*);
    static void EnumerateLanguage();
    static int NFS_STDCALL AcceptLanguage(char*);
    static void EnumerateCountry();
    static int NFS_STDCALL AcceptCountry(char*);
    static int ResolveCodePage(char*);
    static int IsUsable(unsigned long, int);
    static int NFS_STDCALL TableInfo(unsigned long, unsigned long, char*, int);
private:
    static int ResolveIncoming(const volatile LocaleResolutionArguments&);
    static int RewriteAliasIncoming(volatile LocaleAliasArguments&);
    static void EnumerateRequestedLanguage();
    static int AcceptLanguageAndCountryWorker(char*, volatile LocaleCandidateScratch&);
    static int AcceptLanguageWorker(char*, volatile LocaleCandidateScratch&);
    static int AcceptCountryWorker(char*, volatile LocaleCandidateScratch&);
    static int ResolveCodePageIncoming(char* volatile&, char*);
    static int IsUsableIncoming(const volatile LocaleUsabilityArguments&, volatile LocaleCandidateScratch&);
    static int TableInfoIncoming(const volatile LocaleTableArguments&);
};
} // namespace nfs::runtime
