#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_text_separators.h"
#include "game/runtime/locale/locale_name.h"
#include "game/runtime/locale/locale_name_grammar.h"
#include "game/runtime/locale/locale_category_registry.h"
#include "game/runtime/locale/name_resolver.h"
#include "game/memory/byte_memory.h"
#include "game/string/byte_string.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::dead { void EmitEach_7d3e60(void*, int, ...); }

namespace nfs::runtime {
struct __attribute__((may_alias)) LocaleExpansionArguments {
    const char* requested;
    char* answer;
    void* identity;
    void* codePage;
};
static_assert(sizeof(LocaleExpansionArguments) == 16);
struct __attribute__((may_alias)) LocaleExpansionScratch {
    const char* cacheSource;
    LocaleNameFrame parsed;
    unsigned cookie;
};
static_assert(offsetof(LocaleExpansionScratch, parsed) == 4);
static_assert(offsetof(LocaleExpansionScratch, cookie) == 0x98);
static_assert(sizeof(LocaleExpansionScratch) == 0x9c);
struct __attribute__((may_alias)) LocaleNameParseArguments {
    LocaleNameRecord* record;
    const char* text;
};
struct __attribute__((may_alias)) LocaleNameComposeArguments {
    char* answer;
    const LocaleNameRecord* record;
};
static_assert(sizeof(LocaleNameParseArguments) == 8);
static_assert(sizeof(LocaleNameComposeArguments) == 8);
static_assert(offsetof(LocaleNameRecord, country) == 0x40);
static_assert(offsetof(LocaleNameRecord, codepage) == 0x80);
static_assert(sizeof(LocaleNameRecord) == 0x90);
namespace {
using AliasWord = unsigned short __attribute__((may_alias));
using AliasDword = unsigned __attribute__((may_alias));
const char* Advance(const char* text, unsigned offset) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(text) + offset);
}
char* Field(LocaleNameRecord* record, unsigned offset) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(record) + offset);
}
const char* Field(const LocaleNameRecord* record, unsigned offset) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(record) + offset);
}
unsigned char ReadByte(const char* text) {
    return *reinterpret_cast<const volatile unsigned char*>(text);
}
void StoreByte(char* text, unsigned offset, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned>(text) + offset) = value;
}
constexpr unsigned kRequestedNameBytes = 0x82;

struct ResolvedLocaleExpansion {
    unsigned short identity[3];
    unsigned short padding;
    unsigned codePage;
};
static_assert(offsetof(ResolvedLocaleExpansion, codePage) == 8);
static_assert(sizeof(ResolvedLocaleExpansion) == 12);

// The original keeps a separate terminator after the fixed-width copy.
constinit char requestedName[kRequestedNameBytes + 1] = {'C'};
constinit ResolvedLocaleExpansion resolvedName{};

char* ExpandedCache() { return ExpandedLocaleNameCache(); }
char* RequestedCache() {
    return requestedName;
}
unsigned short* ResolvedIdentity() {
    return resolvedName.identity;
}
unsigned* ResolvedPage() {
    return &resolvedName.codePage;
}
} // namespace

const char* LocaleName::WriteInvariant(const volatile LocaleExpansionArguments& input) {
    StoreByte(input.answer, 0, 'C');
    StoreByte(input.answer, 1, 0);
    if (input.identity != nullptr) {
        *reinterpret_cast<volatile AliasWord*>(input.identity) = 0;
        *reinterpret_cast<volatile AliasWord*>(reinterpret_cast<unsigned>(input.identity) + 2u) = 0;
        *reinterpret_cast<volatile AliasWord*>(reinterpret_cast<unsigned>(input.identity) + 4u) = 0;
    }
    if (input.codePage != nullptr)
        *reinterpret_cast<volatile AliasDword*>(input.codePage) = 0;
    return input.answer;
}

const char* LocaleName::PublishExpansion(const volatile LocaleExpansionArguments& input) {
    if (input.identity != nullptr)
        memory::Copy(input.identity, ResolvedIdentity(), 6);
    if (input.codePage != nullptr)
        memory::Copy(input.codePage, ResolvedPage(), 4);
    str::bytes::Copy(input.answer, ExpandedCache());
    return ExpandedCache();
}

bool LocaleName::ResolveAndCache(const volatile LocaleExpansionArguments& input,
                                 LocaleExpansionScratch& scratch) {
    scratch.cacheSource = nullptr;
    if (Parse(&scratch.parsed.record, input.requested) != 0)
        return false;
    if (LocaleNameResolver::Resolve(&scratch.parsed.record,
            ResolvedIdentity(), &scratch.parsed.record) == 0)
        return false;
    const unsigned page = static_cast<volatile unsigned short*>(ResolvedIdentity())[2];
    *reinterpret_cast<volatile AliasDword*>(ResolvedPage()) = page;
    Compose(ExpandedCache(), &scratch.parsed.record);

    if (ReadByte(input.requested) != 0 && str::bytes::Length(input.requested) < kRequestedNameBytes)
        scratch.cacheSource = input.requested;
    else
        scratch.cacheSource = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    static_cast<volatile char*>(RequestedCache())[kRequestedNameBytes] = 0;
    str::bytes::CopyPadded(RequestedCache(), scratch.cacheSource, kRequestedNameBytes);
    return true;
}

const char* LocaleName::ExpandIncoming(const volatile LocaleExpansionArguments& input,
                                        LocaleExpansionScratch& scratch) {
    if (input.requested == nullptr)
        return nullptr;
    if (ReadByte(input.requested) == 'C' && ReadByte(Advance(input.requested, 1)) == 0)
        return WriteInvariant(input);

    bool cached = false;
    if (str::bytes::Length(input.requested) < kRequestedNameBytes) {
        cached = str::bytes::Compare(ExpandedCache(), input.requested) == 0;
        if (!cached)
            cached = str::bytes::Compare(RequestedCache(), input.requested) == 0;
    }
    if (!cached && !ResolveAndCache(input, scratch))
        return nullptr;
    return PublishExpansion(input);
}

int LocaleName::ParseIncoming(volatile LocaleNameParseArguments& input) {
    memory::Fill(input.record, 0, 0x90);
    if (ReadByte(input.text) == 0)
        return 0;
    if (ReadByte(input.text) == '.' && ReadByte(Advance(input.text, 1)) != 0) {
        const char* const source = Advance(input.text, 1);
        char* const destination = Field(input.record, 0x80);
        str::bytes::CopyPadded(destination, source, 0x0f);
        StoreByte(Field(input.record, 0), 0x8f, 0);
        return 0;
    }
    unsigned part = 0;
    for (;;) {
        const unsigned span = str::bytes::SpanUntilAny(input.text,
            LocaleGrammar().componentTerminators);
        if (span == 0)
            return -1;
        const unsigned char stop = ReadByte(Advance(input.text, span));
        unsigned offset;
        if (part == 0 && span < 0x40u && stop != '.')
            offset = 0;
        else if (part == 1 && span < 0x40u && stop != '_')
            offset = 0x40;
        else if (part == 2 && span < 0x10u && (stop == 0 || stop == ','))
            offset = 0x80;
        else
            return -1;
        const char* const source = input.text;
        char* const destination = Field(input.record, offset);
        str::bytes::CopyPadded(destination, source, span);
        if (stop == ',' || stop == 0)
            return 0;
        // The parser advances its real second argument, not a private cursor.
        input.text = Advance(input.text, span + 1u);
        ++part;
    }
}

void LocaleName::ComposeIncoming(const volatile LocaleNameComposeArguments& input) {
    const char* const language = Field(input.record, 0);
    char* const destination = input.answer;
    str::bytes::Copy(destination, language);
    if (ReadByte(Field(input.record, 0x40)) != 0) {
        const char* const country = Field(input.record, 0x40);
        char* const answer = input.answer;
        dead::EmitEach_7d3e60(answer, 2,
            reinterpret_cast<const char*>(NFS_AT(underscoreSeparator)), country);
    }
    if (ReadByte(Field(input.record, 0x80)) != 0) {
        const char* const page = Field(input.record, 0x80);
        char* const answer = input.answer;
        dead::EmitEach_7d3e60(answer, 2,
            reinterpret_cast<const char*>(NFS_AT(dotSeparator)), page);
    }
}
} // namespace nfs::runtime
