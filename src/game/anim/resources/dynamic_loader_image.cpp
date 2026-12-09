#include "game/anim/resources/animation_library_allocators.h"
#include "game/string/byte_string.h"
#include "game/anim/resources/dynamic_loader.h"
#include "game/anim/resources/loaded_image.h"
#include "game/memory/byte_memory.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {

using AllocateImage = void*(unsigned, const char*);
void* Allocate(unsigned size, const char* label) {
    auto* const allocate = ::nfs::anim::ReadAnimationAllocator<AllocateImage, true>();
    return allocate(size, label);
}
unsigned TextLength(unsigned text) {
    unsigned cursor = text;
    while (*reinterpret_cast<const volatile unsigned char*>(cursor) != 0) ++cursor;
    return cursor - text;
}
void CopyText(unsigned destination, unsigned source) {
    unsigned char letter;
    do {
        letter = *reinterpret_cast<const volatile unsigned char*>(source);
        *reinterpret_cast<volatile unsigned char*>(destination) = letter;
        ++source;
        ++destination;
    } while (letter != 0);
}
bool SameSectionName(unsigned name, unsigned wanted) {
    for (unsigned index = 0; index < 8u; ++index) {
        const unsigned char expected = *reinterpret_cast<const volatile unsigned char*>(wanted + index);
        if (expected != *reinterpret_cast<const volatile unsigned char*>(name + index)) return false;
    }
    return true;
}

// This operation holds only the bases held by the native stack frame. Each
// format field and loader field is still read at its original use point.
struct ImageLoad {
    DynamicAnimationLoader& loader;
    LoadedAnimationImage* image;
    ImageHeader* header;
    ImageSection* sections;

    unsigned ResolveOffset(unsigned offset) {
        const unsigned size = loader.sourceSize;
        if (offset < size) return loader.source + offset;
        const unsigned second = loader.options;
        if (second != 0) return second - size + offset;
        if (offset > size) return 0;
        return loader.source + offset;
    }
    ImageSection* Section(unsigned index) {
        return reinterpret_cast<ImageSection*>(reinterpret_cast<unsigned>(sections) + index * 0x28u);
    }
    void RebaseSections() {
        header = reinterpret_cast<ImageHeader*>(loader.source);
        image->header = header;
        const unsigned sectionOffset = header->sectionOffset;
        sections = reinterpret_cast<ImageSection*>(ResolveOffset(sectionOffset));
        image->sections = sections;
        image->symbols = nullptr;
        if (header->sectionCount != 0) {
            unsigned index = 0;
            do {
                ImageSection* const section = Section(index);
                const unsigned offset = section->address;
                section->address = ResolveOffset(offset);
                const unsigned count = header->sectionCount;
                ++index;
                if (index >= count) break;
            } while (true);
        }
    }
    void RewriteNames(unsigned text, unsigned remaining) {
        do {
            const unsigned length = TextLength(text);
            const unsigned char first = *reinterpret_cast<const volatile unsigned char*>(text);
            if (first == '_' && *reinterpret_cast<const volatile unsigned char*>(text + 1u) == '_') {
                const unsigned after = text + 2u;
                const unsigned separator = NFS_AT(rdata_00895698, 0x18);
                char* const mark = const_cast<char*>(::nfs::str::bytes::FindSubstring(
                    reinterpret_cast<const char*>(after), reinterpret_cast<const char*>(separator)));
                if (mark != nullptr) {
                    // Native owns exactly 128 uninitialized local bytes here;
                    // neither bounds checks nor zero initialization are added.
                    char front[0x80];
                    *reinterpret_cast<volatile unsigned char*>(mark) = 0;
                    CopyText(reinterpret_cast<unsigned>(front), after);
                    const unsigned back = reinterpret_cast<unsigned>(mark) + TextLength(separator);
                    const unsigned bytes = TextLength(back) + 1u;
                    memory::Copy(reinterpret_cast<void*>(text), reinterpret_cast<const void*>(back), bytes);
                    *reinterpret_cast<volatile unsigned char*>(text + bytes) = 0x7f;
                    CopyText(text + bytes + 1u, reinterpret_cast<unsigned>(front));
                }
            }
            remaining -= length + 1u;
            text += length + 1u;
        } while (static_cast<int>(remaining) > 0);
    }
    void DecodeSections() {
        const unsigned initialCount = header->sectionCount;
        const unsigned namesIndex = header->sectionNames;
        const unsigned names = Section(namesIndex)->address;
        if (initialCount == 0) return;
        unsigned index = 0;
        do {
            ImageSection* const section = Section(index);
            const unsigned kind = section->kind;
            switch (kind) {
            case 2u: {
                const unsigned link = section->link;
                const unsigned nameOffset = section->nameOffset;
                const unsigned linkedAddress = Section(link)->address;
                const unsigned name = names + nameOffset;
                section->link = linkedAddress;
                if (SameSectionName(name, NFS_AT(rdata_008956BC))) {
                    image->symbols = reinterpret_cast<ImageSymbol*>(section->address);
                    image->symbolCount = section->size / 16;
                }
                break;
            }
            case 3u: {
                const unsigned name = names + section->nameOffset;
                if (SameSectionName(name, NFS_AT(rdata_008956B4))) {
                    const unsigned text = section->address;
                    image->names = text;
                    const int remaining = section->size;
                    if (remaining > 0) RewriteNames(text, static_cast<unsigned>(remaining));
                }
                break;
            }
            case 9u: {
                const unsigned info = section->info;
                const unsigned infoAddress = Section(info)->address;
                const unsigned link = section->link;
                section->info = infoAddress;
                const unsigned linkAddress = Section(link)->address;
                section->link = linkAddress;
                break;
            }
            default: break;
            }
            const unsigned count = header->sectionCount;
            ++index;
            if (index >= count) break;
        } while (true);
    }
    void BuildSymbolChains(const volatile unsigned& incomingTag) {
        image->tag = incomingTag;
        for (unsigned index = 0; index < 0x100u; ++index) image->buckets[index] = 0xffffffffu;
        const unsigned count = static_cast<unsigned>(image->symbolCount);
        auto* const chains = static_cast<volatile unsigned*>(Allocate(
            count << 2, reinterpret_cast<const char*>(NFS_AT(rdata_00895698))));
        const unsigned currentCount = static_cast<unsigned>(image->symbolCount);
        image->chains = chains;
        auto* const defined = static_cast<volatile unsigned char*>(Allocate(
            currentCount, reinterpret_cast<const char*>(NFS_AT(rdata_0089567C))));
        image->defined = defined;
        int limit = image->symbolCount;
        unsigned index = 0;
        if (limit <= 0) return;
        do {
            ImageSymbol* const symbols = image->symbols;
            auto* const symbol = reinterpret_cast<ImageSymbol*>(reinterpret_cast<unsigned>(symbols) + index * 0x10u);
            const unsigned nameOffset = symbol->nameOffset;
            const unsigned names = image->names;
            const unsigned bucket = LoadedAnimationImage::SymbolBucket(
                reinterpret_cast<const char*>(names + nameOffset));
            auto* const currentChains = image->chains;
            const unsigned previous = image->buckets[bucket];
            currentChains[index] = previous;
            image->buckets[bucket] = index;
            const unsigned short section = symbol->section;
            const bool isDefined = section != 0 && section < header->sectionCount;
            auto* const currentDefined = image->defined;
            currentDefined[index] = isDefined ? 1 : 0;
            limit = image->symbolCount;
            ++index;
        } while (static_cast<int>(index) < limit);
    }
    void Publish() {
        auto& registry = *reinterpret_cast<LoadedAnimationImage* volatile*>(NFS_AT(bss_009117E4));
        LoadedAnimationImage* const head = registry;
        image->next = head;
        if (head != nullptr) head->previous = image;
        image->previous = nullptr;
        loader.image = image;
        registry = image;
    }
};
}  // namespace

void DynamicAnimationLoader::Load(unsigned tag) {
    volatile unsigned word = tag;
    LoadArgument(word);
}
void DynamicAnimationLoader::LoadArgument(const volatile unsigned& tag) {
    auto* image = static_cast<LoadedAnimationImage*>(Allocate(0x430, nullptr));
    if (image != nullptr) {
        image->next = nullptr;
        image->names = 0;
        image->unknown0c = 0;
        image->symbolCount = 0;
        image->symbols = nullptr;
        image->sections = nullptr;
        image->header = nullptr;
        image->chains = nullptr;
        image->defined = nullptr;
        image->owner = this;
        image->tag = 0;
    }
    image = Opaque(image);
    ImageLoad operation{*this, image, nullptr, nullptr};
    operation.RebaseSections();
    operation.DecodeSections();
    operation.BuildSymbolChains(tag);
    operation.Publish();
}
}  // namespace nfs::anim
