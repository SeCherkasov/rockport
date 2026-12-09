#pragma once

#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) AssetDescription {
    int state;
    unsigned unk_04;
    unsigned keyLow;
    unsigned keyHigh;
    unsigned keyHash;
    const char* name;
    unsigned folder;

    AssetDescription* Initialize();
};

struct __attribute__((may_alias)) SoundLoadRequest {
    AssetDescription description;
    unsigned char placement;
    unsigned char unk_1d[3];
    void* asset;
    unsigned assetTag;

    SoundLoadRequest* Initialize();
};

// The allocator word is part of the format and is never initialized here.
// Elements are transported as raw words, including stored pointer values.
struct __attribute__((may_alias)) SoundLoadWords {
    unsigned unk_00;
    unsigned char* begin;
    unsigned char* end;
    unsigned char* capacity;

    void Initialize();
    void Clear();
    void ClearCaptured(unsigned char* buffer);
    void ResizeFill(unsigned wanted, unsigned valueWord);
    void Append(const unsigned* value);
    void ReserveResidentBlocks(unsigned count);
    void ReserveUnk4c(unsigned count);
    void InsertRepeated(unsigned char* where, unsigned count, const unsigned* value);
    void InsertResidentBlocks(unsigned char* where, unsigned count, const unsigned* value);
    void InsertUnk4c(unsigned char* where, unsigned count, const unsigned* value);
};

struct __attribute__((may_alias)) AemsLoadTable {
    unsigned unk_00;
    void* entries;
    unsigned count;
    unsigned cursor;
    unsigned size;

    void Clear();
};

struct __attribute__((may_alias)) SoundLoadRecord {
    AssetDescription description;
    unsigned char placement;
    unsigned char unk_1d[3];
    unsigned storageKind;
    void* asset;
    unsigned dataWord;
    unsigned ownedDataWord;
    unsigned fileSize;
    int descriptor;
    unsigned char loaded;
    unsigned char readComplete;
    unsigned char unk_3a[2];
    SoundLoadWords residentBlocks;
    SoundLoadWords unk_4c;
    unsigned unk_5c;
    unsigned lastTouched;
    unsigned unk_64;

    SoundLoadRecord* Construct();
    void Clear();
    void Destroy();
    SoundLoadRecord* TakeFrom(SoundLoadRecord* source);

private:
    struct Lifetime;
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseVector(void* payload);
    static void UnwindVectors(void* payload);
};

class SoundLoadListings {
public:
    static constexpr unsigned kCapacity = 48;

    static SoundLoadRecord* Records() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return records_;
#else
        return reinterpret_cast<SoundLoadRecord*>(0x00912858u);
#endif
    }

    static unsigned Address() {
        return reinterpret_cast<unsigned>(Records());
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static SoundLoadRecord records_[kCapacity];
#endif
};

using AemsLoadRequest = SoundLoadRequest;
using AemsPointerVector = SoundLoadWords;

static_assert(sizeof(AssetDescription) == 0x1c);
static_assert(offsetof(AssetDescription, keyLow) == 8);
static_assert(offsetof(AssetDescription, name) == 0x14);
static_assert(sizeof(SoundLoadRequest) == 0x28);
static_assert(offsetof(SoundLoadRequest, placement) == 0x1c);
static_assert(offsetof(SoundLoadRequest, asset) == 0x20);
static_assert(sizeof(SoundLoadWords) == 0x10);
static_assert(offsetof(SoundLoadWords, begin) == 4);
static_assert(offsetof(SoundLoadWords, end) == 8);
static_assert(offsetof(SoundLoadWords, capacity) == 0xc);
static_assert(sizeof(AemsLoadTable) == 0x14);
static_assert(offsetof(AemsLoadTable, entries) == 4);
static_assert(sizeof(SoundLoadRecord) == 0x68);
static_assert(offsetof(SoundLoadRecord, storageKind) == 0x20);
static_assert(offsetof(SoundLoadRecord, asset) == 0x24);
static_assert(offsetof(SoundLoadRecord, dataWord) == 0x28);
static_assert(offsetof(SoundLoadRecord, readComplete) == 0x39);
static_assert(SoundLoadListings::kCapacity * sizeof(SoundLoadRecord) == 0x1380);
static_assert(offsetof(SoundLoadRecord, descriptor) == 0x34);
static_assert(offsetof(SoundLoadRecord, loaded) == 0x38);
static_assert(offsetof(SoundLoadRecord, residentBlocks) == 0x3c);
static_assert(offsetof(SoundLoadRecord, unk_4c) == 0x4c);
static_assert(offsetof(SoundLoadRecord, lastTouched) == 0x60);
static_assert(offsetof(SoundLoadRecord, unk_64) == 0x64);

}  // namespace nfs::audio
