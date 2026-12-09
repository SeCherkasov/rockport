#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::frontend {

struct FEPackage;
struct FEPackageData;
struct FEPackageFactory;

struct FEPackageDataLink {
    FEPackageDataLink* volatile next;
    FEPackageDataLink* volatile previous;

    static FEPackageData* Record(FEPackageDataLink* link);
    static void NFS_THISCALL Clear(FEPackageDataLink* head);
};

// Only the chunk words consumed by package-data operations are described.
struct FEPackageChunk {
    unsigned kind;
    unsigned size;
    unsigned unk_08;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned unpackedSize;
};

struct FEPackageData {
    unsigned table;
    FEPackageDataLink link;
    unsigned unk_0c;
    unsigned unk_10;
    void* image;
    FEPackageChunk* header;
    void* handler;
    FEPackage* package;
    unsigned short permanent;
    unsigned short useIdleList;
    FEPackageFactory* factory;
    unsigned unk_2c;
    unsigned char unk_30;
    unsigned char pad_31[3];
    unsigned argument;

    FEPackageData* Initialize(FEPackageChunk* chunk);
    static void NFS_THISCALL Destroy(FEPackageData*);
    static FEPackageData* NFS_THISCALL DeleteEntry(FEPackageData*, unsigned flags);
    unsigned Activate(FEPackage* page, unsigned extraWord);
    void Unload();
};

static_assert(sizeof(FEPackageDataLink) == 8);
static_assert(offsetof(FEPackageChunk, unpackedSize) == 0x14);
static_assert(offsetof(FEPackageData, link) == 4);
static_assert(offsetof(FEPackageData, image) == 0x14);
static_assert(offsetof(FEPackageData, header) == 0x18);
static_assert(offsetof(FEPackageData, handler) == 0x1c);
static_assert(offsetof(FEPackageData, package) == 0x20);
static_assert(offsetof(FEPackageData, permanent) == 0x24);
static_assert(offsetof(FEPackageData, useIdleList) == 0x26);
static_assert(offsetof(FEPackageData, factory) == 0x28);
static_assert(offsetof(FEPackageData, unk_2c) == 0x2c);
static_assert(offsetof(FEPackageData, unk_30) == 0x30);
static_assert(offsetof(FEPackageData, argument) == 0x34);
static_assert(sizeof(FEPackageData) == 0x38);

}  // namespace nfs::frontend
