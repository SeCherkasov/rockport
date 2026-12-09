#pragma once

namespace nfs::memory {

// The original lists use 12-byte records and kind 7 terminators. The target
// word is an address, a cdecl callback or a nested list, according to kind.
struct StompEntry {
    unsigned kind;
    union {
        void* storage;
        unsigned (*integerCallback)(unsigned, unsigned);
        long double (*floatCallback)(unsigned, unsigned);
    } target;
    unsigned value;
};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern StompEntry carEffectOverrides[5];
#endif
StompEntry* CarEffectTailList();

union StompSnapshot {
    unsigned char byte;
    unsigned short half;
    unsigned word;
    float floating;
};

StompSnapshot* CaptureEntry(StompEntry* entry, StompSnapshot* cursor);
StompSnapshot* RestoreEntry(StompEntry* entry, StompSnapshot* cursor);
StompSnapshot* CaptureList(StompEntry* entries, StompSnapshot* cursor);
StompSnapshot* RestoreList(StompEntry* entries, StompSnapshot* cursor);

struct Stomper {
    unsigned char enabled;
    unsigned char unk_01[3];
    StompSnapshot* buffer;
    int selected;

    void Initialize();
    void Switch(int index);
    void Capture(int index);
    void Restore();
    void Disable();
    void Reset();
    void RestoreKeepingSelection();
    void CaptureKeepingSelection();
};

static_assert(sizeof(StompEntry) == 0xc);
static_assert(__builtin_offsetof(StompEntry, target) == 4);
static_assert(__builtin_offsetof(StompEntry, value) == 8);
static_assert(sizeof(StompSnapshot) == 4);
static_assert(sizeof(Stomper) == 0xc);
static_assert(__builtin_offsetof(Stomper, buffer) == 4);
static_assert(__builtin_offsetof(Stomper, selected) == 8);

void InitializeStomper();
void ShutdownStomper();
void RestoreStomper();
void EnableStomper();
void DisableStomper();
void UpdateStomper();

}  // namespace nfs::memory
