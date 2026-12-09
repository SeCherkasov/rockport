#include "game/memory/runtime_memory.h"
#include "game/frontend/packages/package_reader.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/engine/fengine.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
bool NFS_THISCALL SetText_5b59c0(void* self, const char* text);

namespace {
using package_reading::Chunk;
using package_reading::Contents;

template <class Function>
Function* Slot(void* object, unsigned index) {
    return reinterpret_cast<Function*>((*static_cast<void***>(object))[index]);
}

unsigned char* NextChunk(unsigned char* chunk) {
    return reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(chunk) + 8u +
        reinterpret_cast<volatile Chunk*>(chunk)->size);
}

struct LibraryName {
    unsigned table;
    LibraryName* next;
    LibraryName* previous;
    const char* name;
    int hash;
};
static_assert(sizeof(LibraryName) == 0x14);

void AppendLibraryName(volatile Contents* contents, LibraryName* node) {
    auto* const fields = static_cast<volatile LibraryName*>(node);
    auto* const tail = static_cast<LibraryName*>(contents->libraryTail);
    if (tail != nullptr) {
        auto* const tailFields = static_cast<volatile LibraryName*>(tail);
        LibraryName* const after = tailFields->next;
        fields->next = after;
        if (after != nullptr) {
            static_cast<volatile LibraryName*>(after)->previous = node;
        }
        fields->previous = tail;
        tailFields->next = node;
    } else {
        auto* const head = static_cast<LibraryName*>(contents->libraryHead);
        fields->next = head;
        if (head != nullptr) {
            static_cast<volatile LibraryName*>(head)->previous = node;
        }
        fields->previous = nullptr;
        contents->libraryHead = node;
    }
    if (contents->libraryTail == tail) {
        contents->libraryTail = node;
    }
    contents->libraryCount = contents->libraryCount + 1u;
}
}  // namespace

void* PackageReader::Build(void* input, void* producer, void* holder,
                           unsigned char objectNames,
                           unsigned char scriptNames,
                           unsigned char library) {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    fields->readObjectNames = objectNames;
    fields->libraryPackage = library;
    fields->readScriptNames = scriptNames;
    fields->source = producer;
    fields->package = nullptr;
    fields->currentObject = nullptr;
    fields->targetParent = nullptr;
    fields->cachedParent = nullptr;
    fields->typeCount = 0;
    fields->typeTable = nullptr;
    fields->field_44 = 0;
    fields->field_40 = 0;
    fields->buttonIndex = 0;
    fields->buttonCount = 0;
    fields->image = static_cast<unsigned char*>(input);
    fields->engine = holder;

    void* result = nullptr;
    if (ReadHeader() && ReadTypeTable() && ReadReferencedPackages() != 0 &&
        ReadLibraryReferences() && ReadResources() &&
        ReadObjectContainers() && ReadResponses() &&
        ReadMessageTargets() != 0) {
        const unsigned char libraryFlag = fields->libraryPackage;
        auto* const built = static_cast<unsigned char*>(fields->package);
        *static_cast<volatile unsigned char*>(built + 0x16) = libraryFlag;
        void* const owner = fields->source;
        void* const pending = fields->package;
        if (static_cast<FEPackage*>(pending)->Startup(owner)) {
            result = fields->package;
            fields->package = nullptr;
        }
    }
    void* const pending = fields->package;
    if (pending != nullptr) {
        using Delete = void NFS_THISCALL(void*, int);
        Slot<Delete>(pending, 0)(pending, 1);
    }
    fields->package = nullptr;
    return result;
}

bool PackageReader::ReadHeader() {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const chunk = fields->image;
    const volatile unsigned* const words =
        reinterpret_cast<const volatile unsigned*>(chunk);
    if (words[0] != 0xe76e4546u || words[2] != 0x64486b50u ||
        words[4] < 0x20000u) {
        return false;
    }
    void* const raw = ::nfs::memory::runtime::Allocate(0xb8u);
    void* built;
    if (raw != nullptr) {
        static_cast<FEPackage*>(raw)->Initialize();
        built = raw;
    } else {
        built = Opaque<void*>(nullptr);
    }
    fields->package = built;
    static_cast<volatile Contents*>(built)->field_8c = 0;
    fields->field_40 = words[6];
    fields->field_44 = words[7];
    unsigned char* const name = chunk + 0x28;
    unsigned char* const libraries = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(name) + words[8]);
    using ReadLibraries = void NFS_THISCALL(void*, const void*);
    SetText_5b59c0(fields->package, reinterpret_cast<const char*>(name));
    CodeAt<ReadLibraries>(0x005b1480u)(fields->package, libraries);
    return true;
}

bool PackageReader::ReadTypeTable() {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const blob = fields->image;
    unsigned char* const end = NextChunk(blob);
    unsigned char* cursor = blob + 8;
    if (reinterpret_cast<volatile Chunk*>(cursor)->tag != 0x53707954u) {
        while (cursor != end) {
            cursor = NextChunk(cursor);
            auto* const chunk = reinterpret_cast<volatile Chunk*>(cursor);
            if (chunk->tag == 0x53707954u) {
                const unsigned count = chunk->size >> 3;
                fields->typeTable = cursor + 8;
                fields->typeCount = count;
                return true;
            }
        }
        if (reinterpret_cast<volatile Chunk*>(cursor)->tag != 0x53707954u) {
            return true;
        }
    }
    const unsigned count = reinterpret_cast<volatile Chunk*>(cursor)->size >> 3;
    fields->typeCount = count;
    fields->typeTable = cursor + 8;
    return true;
}

char PackageReader::ReadReferencedPackages() {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const container = fields->image;
    unsigned char* const end = NextChunk(container);
    unsigned char* record = container + 8;
    for (;;) {
        if (reinterpret_cast<volatile Chunk*>(record)->tag == 0x4c62694cu) {
            break;
        }
        if (record == end) {
            if (reinterpret_cast<volatile Chunk*>(record)->tag != 0x4c62694cu) {
                return 1;
            }
            break;
        }
        record = NextChunk(record);
    }
    unsigned char* const payload = record + 8;
    const unsigned count = *reinterpret_cast<const volatile unsigned*>(payload);
    const volatile unsigned* const offsets =
        reinterpret_cast<const volatile unsigned*>(payload + 4);
    auto* const names = static_cast<Contents*>(fields->package);
    for (unsigned index = 0; index < count; ++index) {
        auto* node = static_cast<LibraryName*>(
            ::nfs::memory::runtime::Allocate(0x14u));
        if (node != nullptr) {
            auto* const entry = static_cast<volatile LibraryName*>(node);
            StoreWord(node, 4, 0xabadcafeu);
            StoreWord(node, 8, 0xabadcafeu);
            entry->table = NFS_AT(rdata_008A2C14, 0x18);
            entry->name = nullptr;
            entry->hash = 0;
        }
        SetText_5b59c0(node, reinterpret_cast<const char*>(
            reinterpret_cast<unsigned>(payload) + offsets[index]));
        if (node != nullptr) {
            AppendLibraryName(names, node);
        }
    }
    auto* named = static_cast<LibraryName*>(
        static_cast<volatile Contents*>(names)->libraryHead);
    while (named != nullptr) {
        auto* const entry = static_cast<volatile LibraryName*>(named);
        auto* const holder = static_cast<FEngine*>(fields->engine);
        FELibraryPackage* const known = holder->FindLibraryByHash(entry->hash);
        if (known != nullptr) {
            auto* const library = static_cast<volatile FELibraryPackage*>(known);
            const unsigned references = static_cast<unsigned>(library->references);
            library->references = static_cast<int>(references + 1u);
            named = entry->next;
            continue;
        }
        // Preserve the established initialized producer-output boundary.
        void* block = nullptr;
        unsigned char owned = 0;
        void* producer = fields->source;
        using Read = void* NFS_THISCALL(void*, const char*, void**, unsigned char*);
        void* const image = Slot<Read>(producer, 0)(
            producer, entry->name, &block, &owned);
        if (image == nullptr) {
            return 0;
        }
        auto* const engine = static_cast<volatile FEngine*>(fields->engine);
        PackageReader context;
        volatile unsigned* const words = reinterpret_cast<volatile unsigned*>(
            &context);
        words[0] = 0;
        words[1] = 0;
        words[3] = 0;
        words[4] = 0;
        words[5] = 0;
        words[12] = 0;
        words[13] = 0;
        words[16] = 0;
        words[17] = 0;
        words[18] = 0;
        words[19] = 0;
        const unsigned char scriptNames = engine->field_3;
        const unsigned char objectNames = engine->field_2;
        void* const source = engine->field_108;
        void* const built = context.Build(image, source,
            const_cast<FEngine*>(engine), objectNames, scriptNames, 1);
        if (owned != 0) {
            ::nfs::memory::runtime::Release(block);
        }
        if (built == nullptr) {
            return 0;
        }
        producer = fields->source;
        using Adopt = void NFS_THISCALL(void*, void*);
        Slot<Adopt>(producer, 3)(producer, built);
        static_cast<volatile FELibraryPackage*>(built)->references = 1;
        static_cast<FEngine*>(fields->engine)->AddLibraryPackage(
            static_cast<FELibraryPackage*>(built));
        named = entry->next;
    }
    return 1;
}

}  // namespace nfs::frontend
