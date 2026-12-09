#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/loaded_image.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
bool SameName(unsigned requested, unsigned stored) {
    for (;;) {
        const unsigned char letter = *reinterpret_cast<const volatile unsigned char*>(requested);
        const unsigned char other = *reinterpret_cast<const volatile unsigned char*>(stored);
        if (letter != other) return false;
        if (letter == 0) return true;
        ++requested;
        ++stored;
    }
}
}  // namespace

unsigned LoadedAnimationImage::SymbolBucket(const char* name) {
    unsigned text = reinterpret_cast<unsigned>(name);
    unsigned hash = 0;
    signed char letter = *reinterpret_cast<const volatile signed char*>(text);
    while (letter != 0) {
        hash = (hash << 4) + static_cast<unsigned>(static_cast<int>(letter));
        const unsigned high = hash & 0xf0000000u;
        if (high != 0) hash ^= high >> 24;
        hash &= ~high;
        ++text;
        letter = *reinterpret_cast<const volatile signed char*>(text);
    }
    return hash & 0xffu;
}

unsigned LoadedAnimationImage::Find(const char* name) {
    volatile unsigned word = reinterpret_cast<unsigned>(name);
    return FindArgument(word);
}

unsigned LoadedAnimationImage::FindArgument(const volatile unsigned& name) {
    ImageSymbol* const heldSymbols = symbols;
    const unsigned hashName = name;
    unsigned index = buckets[SymbolBucket(reinterpret_cast<const char*>(hashName))];
    while (index != 0xffffffffu) {
        auto* const currentDefined = defined;
        if (currentDefined[index] != 0) {
            const unsigned tableNames = names;
            const unsigned requested = name;
            auto* const symbol = reinterpret_cast<ImageSymbol*>(
                reinterpret_cast<unsigned>(heldSymbols) + (index << 4));
            const unsigned offset = symbol->nameOffset;
            if (SameName(requested, tableNames + offset)) {
                const unsigned section = symbol->section;
                if (section > 0) {
                    ImageHeader* const directory = header;
                    const unsigned limit = directory->sectionCount;
                    if (section < limit) {
                        ImageSection* const currentSections = sections;
                        auto* const record = reinterpret_cast<ImageSection*>(
                            reinterpret_cast<unsigned>(currentSections) + section * 0x28u);
                        const unsigned base = record->address;
                        return base + symbol->value;
                    }
                }
            }
        }
        auto* const currentChains = chains;
        index = currentChains[index];
    }
    return 0;
}

LoadedAnimationImage* LoadedAnimationImage::Destroy(unsigned flags) {
    volatile unsigned word = flags;
    return DestroyArgument(*reinterpret_cast<const volatile unsigned char*>(&word));
}

LoadedAnimationImage* LoadedAnimationImage::DestroyArgument(const volatile unsigned char& flags) {
    using Release = void(void*, unsigned);
    auto* const heldChains = chains;
    if (heldChains != nullptr) {
        const unsigned bytes = static_cast<unsigned>(symbolCount) << 2;
        auto* const release = ::nfs::anim::ReadAnimationReleaser<Release, true>();
        release(const_cast<unsigned*>(heldChains), bytes);
    }
    auto* const heldDefined = defined;
    if (heldDefined != nullptr) {
        const unsigned bytes = static_cast<unsigned>(symbolCount);
        auto* const release = ::nfs::anim::ReadAnimationReleaser<Release, true>();
        release(const_cast<unsigned char*>(heldDefined), bytes);
    }
    if ((flags & 1u) != 0) {
        auto* const release = ::nfs::anim::ReadAnimationReleaser<Release, true>();
        release(this, sizeof(LoadedAnimationImage));
    }
    return this;
}
}  // namespace nfs::anim
