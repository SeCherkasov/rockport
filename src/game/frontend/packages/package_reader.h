#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

struct FEObject;
struct FEList;

namespace package_reading {
struct RecordChunk;
}

// A build context, also used on the stack for referenced packages. Only the
// observed prefix is specified; the producer and the resulting package own
// their resources outside this context.
struct PackageReader {
    union { void* package; void* field_0; };
    union { unsigned char* image; unsigned char* field_4; };
    union { unsigned char libraryPackage; unsigned char field_8; };
    union { unsigned char readObjectNames; unsigned char field_9; };
    union { unsigned char readScriptNames; unsigned char field_a; };
    unsigned char unk_0b;
    union { void* currentObject; unsigned field_c; };
    union { void* cachedParent; unsigned field_10; };
    union { void* targetParent; unsigned field_14; };
    union { unsigned char inherited; unsigned char field_18; };
    unsigned char unk_19[3];
    union { void* declaration; void* field_1c; };
    void* field_20;
    union { unsigned layoutColumnIndex; unsigned field_24; };
    union { unsigned layoutRowIndex; unsigned field_28; };
    union { unsigned layoutCellIndex; unsigned field_2c; };
    union { unsigned typeCount; unsigned field_30; };
    union { const void* typeTable; unsigned field_34; };
    union { void* source; void* field_38; };
    union { void* engine; void* field_3c; };
    unsigned field_40;
    unsigned field_44;
    union { unsigned buttonCount; unsigned field_48; };
    union { unsigned buttonIndex; unsigned field_4c; };

    static void NFS_THISCALL __attribute__((naked, noipa)) ApplyLayoutRecord(
        PackageReader*, const package_reading::RecordChunk*);

    static unsigned NFS_THISCALL FindObjectType(PackageReader* self, unsigned key);
    static void NFS_THISCALL ApplyInstanceFlags(
        PackageReader* self, const package_reading::RecordChunk* record);
    static void NFS_THISCALL ApplyMessageFields(
        PackageReader* self, const package_reading::RecordChunk* record);

    static FEObject* NFS_THISCALL CreateObject(PackageReader* self, unsigned kind);

    void* Build(void* image, void* source, void* engine,
                unsigned char objectNames, unsigned char scriptNames,
                unsigned char libraryPackage);
    bool ReadHeader();
    bool ReadTypeTable();
    char ReadReferencedPackages();
    bool ReadLibraryReferences();
    bool ReadResources();
    bool ReadObjectContainers();
    bool ReadResponses();
    unsigned char ReadMessageTargets();
    bool ReadObjects(const void* payload, unsigned length);
    unsigned char ReadMessages(unsigned char* chunks, unsigned length,
                               unsigned char separate);
    bool ReadScripts(unsigned char* chunks, unsigned length);

private:
    friend struct PackageLayoutEntries;
    void ApplyLayoutCell(const package_reading::RecordChunk*, FEList*, unsigned tag,
                         volatile unsigned* scratch);
    void ResetLayoutGrid(FEList*, const package_reading::RecordChunk*);
    static FEObject* CreateKindHeld(PackageReader* self, unsigned kind);
    static FEObject* ConstructWidget(unsigned kind);
    unsigned TrackStorageSize(unsigned kind);

    void ReadButtons(unsigned char* chunk);
    bool ReadObjectBody(unsigned char* chunk);
};

static_assert(sizeof(PackageReader) == 0x50);
static_assert(offsetof(PackageReader, package) == 0);
static_assert(offsetof(PackageReader, image) == 4);
static_assert(offsetof(PackageReader, libraryPackage) == 8);
static_assert(offsetof(PackageReader, readObjectNames) == 9);
static_assert(offsetof(PackageReader, readScriptNames) == 0xa);
static_assert(offsetof(PackageReader, currentObject) == 0xc);
static_assert(offsetof(PackageReader, targetParent) == 0x14);
static_assert(offsetof(PackageReader, inherited) == 0x18);
static_assert(offsetof(PackageReader, declaration) == 0x1c);
static_assert(offsetof(PackageReader, typeCount) == 0x30);
static_assert(offsetof(PackageReader, typeTable) == 0x34);
static_assert(offsetof(PackageReader, source) == 0x38);
static_assert(offsetof(PackageReader, engine) == 0x3c);
static_assert(offsetof(PackageReader, field_40) == 0x40);
static_assert(offsetof(PackageReader, buttonCount) == 0x48);
static_assert(offsetof(PackageReader, buttonIndex) == 0x4c);

// Local views of records handled by the reader. These describe fields only;
// they do not introduce ownership of the external object/script providers.
// Object and Contents describe observed prefixes, not general allocation sizes.
namespace package_reading {

void ConstructArray(void* block, void* elements, unsigned stride, int count,
                    const void* construct, const void* destroy);

struct __attribute__((may_alias)) Chunk {
    static unsigned char* NFS_THISCALL PayloadEnd(Chunk* self);
    static Chunk* NFS_STDCALL FindByTag(Chunk* outer, unsigned tag);

    unsigned tag;
    unsigned size;
};
struct RecordChunk {
    unsigned short tag;
    unsigned short size;
};

struct Object {
    unsigned table;
    Object* next;
    Object* previous;
    unsigned id;
    unsigned field_10;
    unsigned field_14;
    unsigned kind;
    unsigned flags;
    unsigned short field_20;
    unsigned short field_22;
    unsigned field_24;
    unsigned field_28;
    unsigned* slots;
    unsigned hash;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    void* scripts;
    unsigned field_50;
    void* defaultScript;
    unsigned field_58;
    unsigned field_5c;
    unsigned field_60;
    unsigned field_64;
    unsigned field_68;
};

struct Contents {
    unsigned char unk_00[0x64];
    unsigned resourceCount;
    void* resources;
    unsigned targetCount;
    void* targets;
    unsigned unk_74;
    unsigned libraryCount;
    void* libraryHead;
    void* libraryTail;
    unsigned unk_84;
    unsigned* libraryReferences;
    unsigned field_8c;
    void** buttons;
    unsigned buttonCount;
    void* resourceNames;
};

struct Target {
    unsigned key;
    unsigned capacity;
    unsigned count;
    void** items;
};
struct Script {
    unsigned table;
    Script* next;
    Script* previous;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned trackCount;
    unsigned char* tracks;
    unsigned eventCount;
    unsigned* events;
    unsigned field_2c;
    unsigned hash;
};
struct Key {
    unsigned table;
    Key* next;
    Key* previous;
    unsigned time;
    unsigned words[1];
};
struct Track {
    unsigned char kind;
    unsigned char size;
    unsigned char field_2;
    unsigned char field_3;
    unsigned packed;
    unsigned keyTable;
    unsigned keyNext;
    unsigned keyPrevious;
    unsigned firstTime;
    unsigned words[5];
    unsigned char linked;
    unsigned char unk_2d[3];
    unsigned char* head;
    unsigned char* tail;
};
struct Message {
    unsigned table;
    Message* next;
    Message* previous;
    unsigned key;
    unsigned count;
    unsigned char* records;
};
struct MessageRecord {
    unsigned key;
    unsigned field_4;
    unsigned field_8;
};

static_assert(sizeof(Chunk) == 8);
static_assert(sizeof(RecordChunk) == 4);
static_assert(sizeof(Object) == 0x6c);
static_assert(offsetof(Object, scripts) == 0x4c);
static_assert(offsetof(Object, defaultScript) == 0x54);
static_assert(sizeof(Contents) == 0x9c);
static_assert(offsetof(Contents, resourceCount) == 0x64);
static_assert(offsetof(Contents, resources) == 0x68);
static_assert(offsetof(Contents, targets) == 0x70);
static_assert(offsetof(Contents, libraryHead) == 0x7c);
static_assert(offsetof(Contents, buttons) == 0x90);
static_assert(offsetof(Contents, resourceNames) == 0x98);
static_assert(sizeof(Target) == 0x10);
static_assert(sizeof(Script) == 0x34);
static_assert(sizeof(Track) == 0x38);
static_assert(offsetof(Track, packed) == 4);
static_assert(offsetof(Track, linked) == 0x2c);
static_assert(offsetof(Track, head) == 0x30);
static_assert(offsetof(Track, tail) == 0x34);
static_assert(sizeof(MessageRecord) == 0xc);

}  // namespace package_reading
}  // namespace nfs::frontend
