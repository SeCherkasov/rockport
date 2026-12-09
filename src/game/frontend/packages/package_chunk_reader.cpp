#include "game/frontend/packages/package_reader.h"

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short Half __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));

unsigned ReadWord(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(
        reinterpret_cast<unsigned>(base) + offset);
}

unsigned ReadTag(const package_reading::RecordChunk* record) {
    return *reinterpret_cast<const volatile Half*>(record);
}

void* CurrentObject(PackageReader* reader) {
    return *reinterpret_cast<Pointer volatile*>(&reader->currentObject);
}

void StoreObjectWord(void* object, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(object) + offset) = value;
}
}  // namespace

namespace package_reading {
Chunk* NFS_STDCALL Chunk::FindByTag(Chunk* outer, unsigned wantedTag) {
    const unsigned limit = reinterpret_cast<unsigned>(outer) +
                           ReadWord(outer, 4) + 8u;
    unsigned cursor = reinterpret_cast<unsigned>(outer) + 8u;
    if (ReadWord(reinterpret_cast<void*>(cursor), 0) == wantedTag) {
        return reinterpret_cast<Chunk*>(cursor);
    }
    while (cursor != limit) {
        cursor += ReadWord(reinterpret_cast<void*>(cursor), 4) + 8u;
        if (ReadWord(reinterpret_cast<void*>(cursor), 0) == wantedTag) {
            return reinterpret_cast<Chunk*>(cursor);
        }
    }
    // The native terminal path reads the last identifier once more.
    if (ReadWord(reinterpret_cast<void*>(cursor), 0) == wantedTag) {
        return reinterpret_cast<Chunk*>(cursor);
    }
    return nullptr;
}
}  // namespace package_reading

unsigned NFS_THISCALL PackageReader::FindObjectType(
    PackageReader* self, unsigned key) {
    const unsigned count = ReadWord(self, 0x30);
    if (count == 0) {
        return 0;
    }
    const unsigned table = ReadWord(self, 0x34);
    unsigned index = 0;
    do {
        const unsigned record = table + index * 8u;
        if (ReadWord(reinterpret_cast<void*>(record), 0) == key) {
            return ReadWord(reinterpret_cast<void*>(record), 4);
        }
        ++index;
    } while (index < count);
    return 0;
}

void NFS_THISCALL PackageReader::ApplyInstanceFlags(
    PackageReader* self, const package_reading::RecordChunk* record) {
    if (ReadTag(record) != 0x6649u) {
        return;
    }
    void* const target = CurrentObject(self);
    StoreObjectWord(target, 0x5c, ReadWord(record, 4));
}

void NFS_THISCALL PackageReader::ApplyMessageFields(
    PackageReader* self, const package_reading::RecordChunk* record) {
    const unsigned tag = ReadTag(record);
    void* target = CurrentObject(self);
    // Even an unrecognized tag reads the current target in the original.
    asm volatile("" : "+r"(target) : : "memory");
    switch (tag) {
        case 0x314du:
            StoreObjectWord(target, 0x60, ReadWord(record, 4));
            break;
        case 0x324du:
            StoreObjectWord(target, 0x64, ReadWord(record, 4));
            break;
        case 0x334du:
            StoreObjectWord(target, 0x68, ReadWord(record, 4));
            break;
        case 0x614du:
            StoreObjectWord(target, 0x6c, ReadWord(record, 4));
            break;
        case 0x624du:
            StoreObjectWord(target, 0x70, ReadWord(record, 4));
            break;
        case 0x634du:
            StoreObjectWord(target, 0x74, ReadWord(record, 4));
            break;
        default:
            break;
    }
}
}  // namespace nfs::frontend
