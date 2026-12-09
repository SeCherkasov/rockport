#include "game/anim/resources/animation_library_allocators.h"
#include "game/string/byte_string.h"
#include "game/anim/resources/dynamic_loader.h"
#include "game/anim/resources/loaded_image.h"
#include "game/anim/resources/symbol_registries.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using ResolveName = unsigned(unsigned, unsigned char*);
using MakeRuntimeObject = unsigned(unsigned, void*, unsigned*, unsigned char*, unsigned);
using Allocate = void*(unsigned, unsigned);

struct __attribute__((may_alias)) ImportRecord {
    unsigned volatile nameOffset;
    unsigned volatile value;
    unsigned char unknown08[4];
    unsigned char volatile flags;
    unsigned char volatile origin;
    unsigned short volatile section;
};
struct __attribute__((may_alias)) Relocation {
    unsigned volatile offset;
    union {
        unsigned volatile encodedSymbol;
        unsigned char volatile kind;
    };
};
struct __attribute__((may_alias)) ImportSection {
    unsigned unknown00;
    int volatile kind;
    unsigned char unknown08[8];
    unsigned volatile payload;
    int volatile byteLength;
    ImportRecord* volatile records;
    unsigned volatile siteBase;
    unsigned char unknown20[8];
};
struct __attribute__((may_alias)) ImportDirectory {
    unsigned char unknown00[0x30];
    unsigned short volatile sectionCount;
};
struct __attribute__((may_alias)) ImportImage {
    ImportImage* volatile next;
    unsigned char unknown04[4];
    unsigned volatile names;
    unsigned char volatile bound;
    unsigned char unknown0d[0xb];
    ImportSection* volatile sections;
    ImportDirectory* volatile directory;
    unsigned char unknown20[0x40c];
    ResolveName* volatile resolve;
};
struct __attribute__((packed, may_alias)) RelocationSite {
    union {
        unsigned volatile word;
        unsigned short volatile half;
    };
};
static_assert(sizeof(ImportRecord) == 0x10);
static_assert(offsetof(ImportRecord, flags) == 0xc);
static_assert(offsetof(ImportRecord, origin) == 0xd);
static_assert(offsetof(ImportRecord, section) == 0xe);
static_assert(sizeof(Relocation) == 8);
static_assert(offsetof(Relocation, kind) == 4);
static_assert(sizeof(ImportSection) == 0x28);
static_assert(offsetof(ImportSection, kind) == 4);
static_assert(offsetof(ImportSection, payload) == 0x10);
static_assert(offsetof(ImportSection, byteLength) == 0x14);
static_assert(offsetof(ImportSection, records) == 0x18);
static_assert(offsetof(ImportSection, siteBase) == 0x1c);
static_assert(offsetof(ImportDirectory, sectionCount) == 0x30);
static_assert(offsetof(ImportImage, names) == 8);
static_assert(offsetof(ImportImage, bound) == 0xc);
static_assert(offsetof(ImportImage, sections) == 0x18);
static_assert(offsetof(ImportImage, directory) == 0x1c);
static_assert(offsetof(ImportImage, resolve) == 0x42c);

unsigned FindModuleSymbol(unsigned name, void* module) {
    return static_cast<LoadedAnimationImage*>(module)->Find(reinterpret_cast<const char*>(name));
}

class MissingImports {
public:
    void Remember(ImportImage& image, ImportRecord& record) {
        if (any_ == 0) any_ = 1;
        if (count_ >= 32) return;
        if (count_ != 0) {
            const unsigned names = image.names;
            const unsigned offset = record.nameOffset;
            const unsigned name = names + offset;
            for (unsigned index = 0; index < count_; ++index) {
                if (name == names_[index]) return;
            }
        }
        const unsigned names = image.names;
        const unsigned offset = record.nameOffset;
        names_[count_] = names + offset;
        ++count_;
    }
private:
    unsigned char volatile any_ = 0;
    unsigned count_ = 0;
    unsigned volatile names_[32];
};

class ImportBinding {
public:
    ImportBinding(DynamicAnimationLoader& loader, ImportImage& image,
                  ImportSection* sections, ImportDirectory& directory)
        : loader_(loader), image_(image), sections_(sections), directory_(directory) {}

    void BindSections(unsigned initialCount) {
        if (initialCount == 0) return;
        unsigned index = 0;
        auto* section = sections_;
        do {
            if (section->kind == 9) BindSection(*section);
            const unsigned count = directory_.sectionCount;
            ++index;
            section = reinterpret_cast<ImportSection*>(reinterpret_cast<unsigned>(section) + 0x28u);
            if (index >= count) break;
        } while (true);
    }

private:
    ImportSection* Section(unsigned index) const {
        return reinterpret_cast<ImportSection*>(reinterpret_cast<unsigned>(sections_) + index * 0x28u);
    }
    unsigned NameOffsetFirst(ImportRecord& record) const {
        const unsigned offset = record.nameOffset;
        const unsigned names = image_.names;
        return offset + names;
    }
    unsigned NameBaseFirst(ImportRecord& record) const {
        const unsigned names = image_.names;
        const unsigned offset = record.nameOffset;
        return names + offset;
    }
    void Publish(ImportRecord& record, unsigned address, unsigned char origin) {
        record.section = 1;
        const unsigned firstSection = Section(1)->payload;
        record.value = address - firstSection;
        record.origin = origin;
    }
    bool FindInOtherImages(ImportRecord& record) {
        auto* node = *reinterpret_cast<ImportImage* volatile*>(NFS_AT(bss_009117E4));
        while (node != nullptr) {
            if (node != &image_) {
                const unsigned name = NameOffsetFirst(record);
                const unsigned found = FindModuleSymbol(name, node);
                if (found != 0) {
                    Publish(record, found, 2);
                    return true;
                }
            }
            node = node->next;
        }
        return false;
    }
    bool FindInImage(ImportRecord& record) {
        ResolveName* const resolve = image_.resolve;
        if (resolve == nullptr) return false;
        const unsigned name = NameBaseFirst(record);
        unsigned char found;
        const unsigned value = resolve(name, &found);
        if (found == 0) return false;
        Publish(record, value, 3);
        return true;
    }
    bool FindInGlobals(ImportRecord& record) {
        const unsigned name = NameOffsetFirst(record);
        unsigned char found;
        const unsigned value = AnimationSymbols::Find(
            reinterpret_cast<const char*>(name), &found);
        if (found == 0) return false;
        Publish(record, value, 4);
        return true;
    }
    bool MakeRuntimeImport(ImportRecord& record) {
        const unsigned name = NameOffsetFirst(record);
        auto* terminator = reinterpret_cast<const volatile unsigned char*>(name);
        while (*terminator != 0) ++terminator;
        unsigned tail = reinterpret_cast<unsigned>(terminator) + 1u;
        if (*reinterpret_cast<const volatile unsigned char*>(tail) == 0x7f) ++tail;
        else --tail;
        if (::nfs::str::bytes::ComparePrefix(
                reinterpret_cast<const char*>(NFS_AT(rdata_008954E0)),
                reinterpret_cast<const char*>(name), 0xfu) != 0) return false;
        const unsigned suffix = name + 0xfu;
        auto& loaders = AnimationSymbolTables::LoaderRegistry();
        const char* const lookupName = reinterpret_cast<const char*>(tail);
        unsigned char hasMaker;
        auto* const make = reinterpret_cast<MakeRuntimeObject*>(
            loaders.first.Find(lookupName, &hasMaker));
        if (hasMaker == 0 || make == nullptr) return false;
        unsigned char hasDestructor;
        const unsigned extra = loaders.second.Find(lookupName, &hasDestructor);
        const unsigned destroy = hasDestructor != 0 ? extra : 0;
        volatile unsigned argument;
        unsigned char keep = 0;
        const unsigned made = make(suffix, &loader_, const_cast<unsigned*>(&argument), &keep, name);
        if (keep != 0 && made != 0) {
            auto* const allocate = ::nfs::anim::ReadAnimationAllocator<Allocate, true>();
            auto* const allocation = static_cast<DynamicRuntimeObject*>(allocate(0x10, 0));
            if (allocation != nullptr) {
                const unsigned capturedArgument = argument;
                allocation->destroy = reinterpret_cast<DestroyRuntimeObject*>(destroy);
                allocation->first = made;
                allocation->second = capturedArgument;
                allocation->next = nullptr;
            }
            // The native null-allocation arm still links through address zero.
            auto* const node = Opaque(allocation);
            DynamicRuntimeObject* const previous = loader_.runtimeObjects;
            node->next = previous;
            loader_.runtimeObjects = node;
        }
        Publish(record, made, 5);
        return true;
    }
    unsigned ResolveRecord(ImportRecord& record) {
        for (;;) {
            const unsigned kind = record.flags & 0xfu;
            if (kind > 3) return 0;
            const unsigned namedSection = record.section;
            if (namedSection != 0) {
                const unsigned count = directory_.sectionCount;
                if (namedSection < count) {
                    const unsigned base = Section(namedSection)->payload;
                    const unsigned relative = record.value;
                    return base + relative;
                }
            }
            if (FindInOtherImages(record)) continue;
            if (FindInImage(record)) continue;
            if (FindInGlobals(record)) continue;
            if (MakeRuntimeImport(record)) continue;
            missing_.Remember(image_, record);
            return record.value;
        }
    }
    static void ApplyRelocation(Relocation& relocation, unsigned siteBase, unsigned value) {
        const unsigned char kind = relocation.kind;
        const unsigned offset = relocation.offset;
        auto* const site = reinterpret_cast<RelocationSite*>(offset + siteBase);
        // This DWORD read occurs even for half-word and ignored relocation kinds.
        const unsigned held = site->word;
        switch (kind) {
        case 2:
            site->word = held + value;
            break;
        case 4: {
            const unsigned field = held & 0x3ffffffu;
            unsigned mixed = (value + field * 4u) >> 2;
            mixed ^= held;
            mixed &= 0x3ffffffu;
            site->word = mixed ^ held;
            break;
        }
        case 5: {
            const unsigned short half = site->half;
            site->half = static_cast<unsigned short>(half + (value >> 16));
            break;
        }
        case 6: {
            const unsigned short half = site->half;
            site->half = static_cast<unsigned short>(half + value);
            break;
        }
        default:
            break;
        }
    }
    void BindSection(ImportSection& section) {
        const int length = section.byteLength;
        const unsigned entryAddress = section.payload;
        const unsigned siteBase = section.siteBase;
        ImportRecord* const records = section.records;
        unsigned remaining = static_cast<unsigned>(length / 8);
        auto* relocation = reinterpret_cast<Relocation*>(entryAddress);
        while (remaining != 0) {
            const unsigned encoded = relocation->encodedSymbol;
            auto* const record = reinterpret_cast<ImportRecord*>(
                reinterpret_cast<unsigned>(records) + ((encoded >> 8) << 4));
            const unsigned value = ResolveRecord(*record);
            ApplyRelocation(*relocation, siteBase, value);
            relocation = reinterpret_cast<Relocation*>(reinterpret_cast<unsigned>(relocation) + 8u);
            --remaining;
        }
    }

    DynamicAnimationLoader& loader_;
    ImportImage& image_;
    ImportSection* const sections_;
    ImportDirectory& directory_;
    MissingImports missing_;
};
}  // namespace

void DynamicAnimationLoader::ResolveImports() {
    auto* const held = static_cast<ImportImage*>(image);
    if (held == nullptr) return;
    if (held->bound != 0) return;
    ImportSection* const sections = held->sections;
    ImportDirectory* const directory = held->directory;
    held->bound = 1;
    const unsigned count = directory->sectionCount;
    ImportBinding(*this, *held, sections, *directory).BindSections(count);
    RunConstructors();
    unknown2c = 1;
}
}  // namespace nfs::anim
