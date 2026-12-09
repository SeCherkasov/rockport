#pragma once
#include <cstddef>

namespace nfs::anim {
struct DynamicAnimationLoader;
struct __attribute__((may_alias)) ImageHeader {
    unsigned char unknown00[0x20];
    unsigned volatile sectionOffset;
    unsigned char unknown24[0xc];
    unsigned short volatile sectionCount;
    unsigned short volatile sectionNames;
};
struct __attribute__((may_alias)) ImageSection {
    unsigned volatile nameOffset;
    unsigned volatile kind;
    unsigned char unknown08[8];
    unsigned volatile address;
    int volatile size;
    unsigned volatile link;
    unsigned volatile info;
    unsigned char unknown20[8];
};
struct __attribute__((may_alias)) ImageSymbol {
    unsigned volatile nameOffset;
    unsigned volatile value;
    unsigned char unknown08[6];
    unsigned short volatile section;
};
struct __attribute__((may_alias)) LoadedAnimationImage {
    LoadedAnimationImage* volatile next;
    LoadedAnimationImage* volatile previous;
    unsigned volatile names;
    unsigned char volatile unknown0c;
    unsigned char unknown0d[3];
    int volatile symbolCount;
    ImageSymbol* volatile symbols;
    ImageSection* volatile sections;
    ImageHeader* volatile header;
    unsigned volatile buckets[0x100];
    unsigned volatile* volatile chains;
    unsigned char volatile* volatile defined;
    DynamicAnimationLoader* volatile owner;
    unsigned volatile tag;

    static unsigned SymbolBucket(const char* name);
    unsigned Find(const char* name);
    LoadedAnimationImage* Destroy(unsigned flags);
private:
    friend struct LoadedImageEntries;
    unsigned FindArgument(const volatile unsigned& name);
    LoadedAnimationImage* DestroyArgument(const volatile unsigned char& flags);
};
static_assert(offsetof(ImageHeader, sectionOffset) == 0x20);
static_assert(offsetof(ImageHeader, sectionCount) == 0x30);
static_assert(offsetof(ImageHeader, sectionNames) == 0x32);
static_assert(sizeof(ImageSection) == 0x28);
static_assert(offsetof(ImageSection, address) == 0x10);
static_assert(offsetof(ImageSection, size) == 0x14);
static_assert(offsetof(ImageSection, link) == 0x18);
static_assert(offsetof(ImageSection, info) == 0x1c);
static_assert(sizeof(ImageSymbol) == 0x10);
static_assert(offsetof(ImageSymbol, section) == 0xe);
static_assert(sizeof(LoadedAnimationImage) == 0x430);
static_assert(offsetof(LoadedAnimationImage, names) == 8);
static_assert(offsetof(LoadedAnimationImage, symbolCount) == 0x10);
static_assert(offsetof(LoadedAnimationImage, symbols) == 0x14);
static_assert(offsetof(LoadedAnimationImage, sections) == 0x18);
static_assert(offsetof(LoadedAnimationImage, header) == 0x1c);
static_assert(offsetof(LoadedAnimationImage, buckets) == 0x20);
static_assert(offsetof(LoadedAnimationImage, chains) == 0x420);
static_assert(offsetof(LoadedAnimationImage, defined) == 0x424);
static_assert(offsetof(LoadedAnimationImage, owner) == 0x428);
static_assert(offsetof(LoadedAnimationImage, tag) == 0x42c);

static_assert(offsetof(ImageSymbol, value) == 4);
}  // namespace nfs::anim
