#include "game/anim/resources/dynamic_loader.h"

namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) ImageSymbol {
    unsigned volatile nameOffset;
    unsigned volatile value;
    unsigned char unknown08[5];
    unsigned char volatile kind;
    unsigned short volatile section;
};
struct __attribute__((may_alias)) ImageSection {
    unsigned char unknown00[0x10];
    unsigned volatile base;
    unsigned char unknown14[0x14];
};
struct __attribute__((may_alias)) ImageDirectory {
    unsigned char unknown00[0x30];
    unsigned short volatile sectionCount;
};
struct __attribute__((may_alias)) SymbolImage {
    unsigned char unknown00[8];
    const volatile unsigned char* volatile names;
    unsigned char unknown0c[4];
    int volatile symbolCount;
    ImageSymbol* volatile symbols;
    ImageSection* volatile sections;
    ImageDirectory* volatile directory;
};
struct __attribute__((may_alias)) SymbolOutput {
    unsigned volatile name;
    unsigned volatile nameEnd;
    unsigned volatile value;
    unsigned char volatile plain;
    unsigned char unknown0d[3];
};
static_assert(sizeof(ImageSymbol) == 0x10);
static_assert(offsetof(ImageSymbol, kind) == 0xd);
static_assert(offsetof(ImageSymbol, section) == 0xe);
static_assert(sizeof(ImageSection) == 0x28);
static_assert(offsetof(ImageSection, base) == 0x10);
static_assert(offsetof(ImageDirectory, sectionCount) == 0x30);
static_assert(offsetof(SymbolImage, names) == 8);
static_assert(offsetof(SymbolImage, symbolCount) == 0x10);
static_assert(offsetof(SymbolImage, symbols) == 0x14);
static_assert(offsetof(SymbolImage, sections) == 0x18);
static_assert(offsetof(SymbolImage, directory) == 0x1c);
static_assert(sizeof(SymbolOutput) == 0x10);
static_assert(offsetof(SymbolOutput, plain) == 0xc);

void* EmptySymbol(const volatile unsigned* words) {
    auto* const output = reinterpret_cast<SymbolOutput*>(words[0]);
    output->name = 0;
    output->value = 0;
    // Native copies two uninitialized local words here. Retain the existing
    // port's caller-word policy rather than fabricate values for that boundary.
    return output;
}
}  // namespace

void* DynamicAnimationLoader::ReadSymbol(void* output, int index) {
    volatile unsigned words[2] = {reinterpret_cast<unsigned>(output), static_cast<unsigned>(index)};
    return ReadSymbolArguments(words);
}

void* DynamicAnimationLoader::ReadSymbolArguments(const volatile unsigned* words) {
    auto* const held = static_cast<SymbolImage*>(image);
    if (held == nullptr) return EmptySymbol(words);
    const int index = static_cast<int>(words[1]);
    ImageSymbol* const symbols = held->symbols;
    if (index < 0) return EmptySymbol(words);
    const int count = held->symbolCount;
    if (index >= count) return EmptySymbol(words);
    auto* const symbol = reinterpret_cast<ImageSymbol*>(
        reinterpret_cast<unsigned>(symbols) + static_cast<unsigned>(index) * 0x10u);
    const unsigned offset = symbol->nameOffset;
    const auto* const names = held->names;
    const unsigned name = reinterpret_cast<unsigned>(names) + offset;
    auto* terminator = reinterpret_cast<const volatile unsigned char*>(name);
    while (*terminator != 0) ++terminator;
    const unsigned end = reinterpret_cast<unsigned>(terminator);
    const unsigned char marker = *reinterpret_cast<const volatile unsigned char*>(end + 1u);
    const unsigned nameEnd = marker == 0x7f ? end + 2u : end;
    const unsigned char kind = symbol->kind;
    const unsigned char plain = kind >= 2 && kind <= 5 ? 0 : 1;
    const unsigned short section = symbol->section;
    unsigned value = 0;
    if (kind == 1) {
        value = symbol->value;
    } else if (section > 0) {
        ImageDirectory* const directory = held->directory;
        const unsigned short sectionCount = directory->sectionCount;
        if (section < sectionCount) {
            ImageSection* const sections = held->sections;
            auto* const selected = reinterpret_cast<ImageSection*>(
                reinterpret_cast<unsigned>(sections) + static_cast<unsigned>(section) * 0x28u);
            const unsigned base = selected->base;
            const unsigned relative = symbol->value;
            value = base + relative;
        }
    }
    auto* const output = reinterpret_cast<SymbolOutput*>(words[0]);
    output->name = name;
    output->nameEnd = nameEnd;
    output->value = value;
    // Only this byte is defined in the native fourth scratch word. Its upper
    // bytes keep the existing port policy, independently of the typed prefix.
    output->plain = plain;
    return output;
}
}  // namespace nfs::anim
