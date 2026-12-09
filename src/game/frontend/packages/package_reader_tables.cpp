#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/packages/package_reader.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Resize_5b1e80(void* self, unsigned count);
void NFS_THISCALL Resize_5b6f20(void* self, unsigned count);
unsigned char NFS_THISCALL VisitRowsUntilRefused_5b1560(void* self, void* visitor);

namespace package_reading {
namespace {
struct ArrayConstruction {
    void* block;
    void* elements;
    unsigned stride;
    int count;
    const void* construct;
    const void* destroy;
    volatile bool armed;
};

void RaiseElements(void* payload) {
    auto& scope = *static_cast<ArrayConstruction*>(payload);
    *static_cast<volatile unsigned*>(scope.block) =
        static_cast<unsigned>(scope.count);
    ::nfs::array::ConstructElements(scope.elements, scope.stride, scope.count,
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(scope.construct),
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(scope.destroy));
    scope.armed = false;
}

void ReleaseFailedArray(void* payload) {
    auto& scope = *static_cast<ArrayConstruction*>(payload);
    if (scope.armed) {
        scope.armed = false;
        ::nfs::memory::runtime::Release(scope.block);
    }
}
}  // namespace

// The vector iterator owns completed elements; this credit owns only the
// allocation while that iterator constructs the array.
void ConstructArray(void* block, void* elements, unsigned stride, int count,
                    const void* construct, const void* destroy) {
    ArrayConstruction scope{block, elements, stride, count,
                            construct, destroy, true};
    platform::RunWithRuntimeCleanup(RaiseElements, ReleaseFailedArray, &scope);
}
}  // namespace package_reading

namespace {
using namespace package_reading;

unsigned Word(const void* pointer, unsigned byteOffset) {
    return *reinterpret_cast<const volatile unsigned*>(
        reinterpret_cast<unsigned>(pointer) + byteOffset);
}
unsigned Half(const void* pointer, unsigned byteOffset) {
    return *reinterpret_cast<const volatile unsigned short*>(
        reinterpret_cast<unsigned>(pointer) + byteOffset);
}
unsigned char* NextChunk(unsigned char* chunk) {
    return reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(chunk) + 8u + Word(chunk, 4));
}

void CopyNames(void* destination, const void* source, unsigned size) {
    unsigned words = size >> 2;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(words)
                     :
                     : "memory", "cc");
    unsigned bytes = size & 3u;
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(bytes)
                     :
                     : "memory", "cc");
}

struct Visitor {
    unsigned table;
    unsigned key;
    void* found;
};
struct TargetVisit {
    PackageReader* reader;
    unsigned offset;
    Visitor visitor;
    Target* target;
    unsigned capacity;
    unsigned count;
    volatile bool armed;
};

void FindTarget(void* payload) {
    auto& scope = *static_cast<TargetVisit*>(payload);
    auto* const reader = static_cast<volatile PackageReader*>(scope.reader);
    VisitRowsUntilRefused_5b1560(reader->package, &scope.visitor);
    auto* const package = static_cast<volatile Contents*>(reader->package);
    auto* const target = reinterpret_cast<Target*>(
        reinterpret_cast<unsigned>(package->targets) + scope.offset);
    scope.target = target;
    scope.capacity = static_cast<volatile Target*>(target)->capacity;
    scope.count = static_cast<volatile Target*>(target)->count;
}

void ResetTargetVisitor(void* payload) {
    auto& scope = *static_cast<TargetVisit*>(payload);
    if (scope.armed) {
        scope.armed = false;
        static_cast<volatile Visitor*>(&scope.visitor)->table =
            NFS_AT(rdata_0089B05C, 8);
    }
}
}  // namespace

bool PackageReader::ReadLibraryReferences() {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const outer = fields->image;
    unsigned char* const end = NextChunk(outer);
    unsigned char* chunk = outer + 8;
    for (;;) {
        if (Word(chunk, 0) == 0x5262694cu) {
            break;
        }
        if (chunk == end) {
            if (Word(chunk, 0) != 0x5262694cu) {
                return static_cast<volatile Contents*>(fields->package)->libraryCount == 0;
            }
            break;
        }
        chunk = NextChunk(chunk);
    }
    const unsigned size = Word(chunk, 4);
    if (size % 12u != 0) {
        return false;
    }
    unsigned remaining = size / 12u;
    const volatile unsigned* source =
        reinterpret_cast<const volatile unsigned*>(chunk + 8);
    Resize_5b1e80(fields->package, remaining);
    volatile unsigned* target =
        static_cast<volatile Contents*>(fields->package)->libraryReferences;
    for (; remaining != 0; --remaining) {
        target[0] = source[0];
        target[1] = source[1];
        target[2] = source[2];
        source += 3;
        target += 3;
    }
    return true;
}

bool PackageReader::ReadResources() {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const block = fields->image;
    unsigned char* chunk = block + 8;
    unsigned char* const end = NextChunk(block);
    for (;;) {
        if (Word(chunk, 0) == 0xcc736552u) {
            break;
        }
        if (chunk == end) {
            if (Word(chunk, 0) != 0xcc736552u) {
                return false;
            }
            break;
        }
        chunk = NextChunk(chunk);
    }
    if (Word(chunk, 8) != 0x6d4e7352u) {
        return false;
    }
    unsigned char* const records = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(chunk) + 0x10u + Word(chunk, 0xc));
    if (Word(records, 0) != 0x71527352u) {
        return false;
    }
    auto* const owner = static_cast<volatile Contents*>(fields->package);
    const unsigned count = Word(records, 8);
    owner->resourceCount = count;
    if (count == 0) {
        return true;
    }
    void* const table = memory::runtime::Allocate(count * 0x18u);
    static_cast<volatile Contents*>(fields->package)->resources = table;
    void* const names = memory::runtime::Allocate(Word(chunk, 0xc));
    static_cast<volatile Contents*>(fields->package)->resourceNames = names;
    const unsigned char* source = records + 0xc;
    unsigned recordOffset = 0;
    for (unsigned index = 0; index < count; ++index) {
        // Each destination is captured before its corresponding source word.
        for (unsigned wordOffset = 0; wordOffset < 0x18u; wordOffset += 4u) {
            void* const target =
                static_cast<volatile Contents*>(fields->package)->resources;
            const unsigned value = Word(source, wordOffset);
            *reinterpret_cast<volatile unsigned*>(
                reinterpret_cast<unsigned>(target) + recordOffset + wordOffset) = value;
        }
        source = reinterpret_cast<const unsigned char*>(
            reinterpret_cast<unsigned>(source) + 0x18u);
        recordOffset += 0x18u;
    }
    const unsigned namesSize = Word(chunk, 0xc);
    void* const destination =
        static_cast<volatile Contents*>(fields->package)->resourceNames;
    CopyNames(destination, chunk + 0x10, namesSize);
    recordOffset = 0;
    for (unsigned index = 0; index < count; ++index) {
        auto* const current = static_cast<volatile Contents*>(fields->package);
        void* const tableBase = current->resources;
        void* const namesBase = current->resourceNames;
        volatile unsigned* const name = reinterpret_cast<volatile unsigned*>(
            reinterpret_cast<unsigned>(tableBase) + recordOffset + 4u);
        const unsigned value = *name;
        recordOffset += 0x18u;
        *name = value + reinterpret_cast<unsigned>(namesBase);
    }
    return true;
}

bool PackageReader::ReadResponses() {
    unsigned char* const outer = static_cast<volatile PackageReader*>(this)->image;
    unsigned char* const end = NextChunk(outer);
    unsigned char* chunk = outer + 8;
    for (;;) {
        if (Word(chunk, 0) == 0x52676b50u) {
            ReadMessages(chunk + 8, Word(chunk, 4), 1);
            return true;
        }
        if (chunk == end) {
            if (Word(chunk, 0) == 0x52676b50u) {
                ReadMessages(chunk + 8, Word(chunk, 4), 1);
            }
            return true;
        }
        chunk = NextChunk(chunk);
    }
}

unsigned char PackageReader::ReadMessageTargets() {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const container = fields->image;
    unsigned char* const containerEnd = NextChunk(container);
    unsigned char* chunk = container + 8;
    if (Word(chunk, 0) != 0x67726154u) {
        while (chunk != containerEnd) {
            chunk = NextChunk(chunk);
            if (Word(chunk, 0) == 0x67726154u) {
                break;
            }
        }
    }
    if (Word(chunk, 0) != 0x67726154u) {
        return 1;
    }
    unsigned char* record = chunk + 8;
    unsigned char* const recordEnd = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(record) + Word(chunk, 4));
    if (record >= recordEnd) {
        return 1;
    }
    unsigned offset = 0;
    do {
        const unsigned tag = Half(record, 0);
        if (tag == 0x6354u) {
            const unsigned count = Word(record, 4);
            static_cast<volatile Contents*>(fields->package)->targetCount = count;
            void* const block = memory::runtime::Allocate(count * 0x10u + 4u);
            unsigned char* elements = nullptr;
            if (block != nullptr) {
                elements = static_cast<unsigned char*>(block) + 4;
                ConstructArray(block, elements, 0x10u, static_cast<int>(count),
                               CodeAddress<const void*>(0x005ad800u),
                               CodeAddress<const void*>(0x005ad810u));
            }
            static_cast<volatile Contents*>(fields->package)->targets = elements;
        } else if (tag == 0x744du) {
            auto* const target = reinterpret_cast<Target*>(
                reinterpret_cast<unsigned>(
                    static_cast<volatile Contents*>(fields->package)->targets) +
                offset);
            const unsigned size = Half(record, 2);
            static_cast<volatile Target*>(target)->key = Word(record, 4);
            const unsigned keys = (size >> 2) - 1u;
            void* const slots = reinterpret_cast<void*>(
                reinterpret_cast<unsigned>(
                    static_cast<volatile Contents*>(fields->package)->targets) +
                offset);
            Resize_5b6f20(slots, keys);
            for (unsigned index = 0; index != keys; ++index) {
                TargetVisit visit{this, offset,
                    {NFS_AT(rdata_008A2CA4, 0xc),
                     Word(record, 8u + index * 4u), nullptr},
                    nullptr, 0, 0, true};
                platform::RunWithRuntimeCleanup(FindTarget, ResetTargetVisitor,
                                                &visit);
                auto* const slot = static_cast<volatile Target*>(visit.target);
                if (visit.count == visit.capacity) {
                    Resize_5b6f20(visit.target, visit.capacity + 1u);
                }
                const unsigned count = slot->count;
                void** const items = slot->items;
                void* const found = static_cast<volatile Visitor*>(
                    &visit.visitor)->found;
                items[count] = found;
                slot->count = slot->count + 1u;
            }
            offset += 0x10u;
        }
        record = reinterpret_cast<unsigned char*>(
            reinterpret_cast<unsigned>(record) + Half(record, 2) + 4u);
    } while (record < recordEnd);
    return 1;
}

}  // namespace nfs::frontend
