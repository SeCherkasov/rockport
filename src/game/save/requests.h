#pragma once

#include <cstddef>

namespace nfs::save { struct SaveStorageBackend; }

namespace nfs::save {

struct SaveRequestPair;
struct SavePayloadSizes;
struct StorageConsumerEntries;
struct StorageConsumerFrame;
struct StorageNotificationFrame;
struct StorageNotificationEntries;

// The file records referenced by kind 0x10 have a different stride from requests.
struct SaveFileEntry {
    char name[0x40];
    unsigned unk_40;
    unsigned unk_44;
    unsigned unk_48;
    unsigned metadata[4];
    unsigned char selected;
    unsigned char unk_5d[3];
    unsigned Clear();
    SavePayloadSizes ReadPayloadSizes() const;
    unsigned ReadFirstPayloadBytes() const;
    void Initialize(const char* source, unsigned first, unsigned second,
                    unsigned third, const unsigned* extra);
private:
    friend struct StorageConsumerEntries;
    void InitializeBorrowed(volatile unsigned* words, StorageConsumerFrame* registers);
};

struct SaveRequest {
    unsigned kind;
    // Kind 0x40 holds an inline name/metadata here; other kinds use words.
    unsigned payload[20];

    unsigned InitializeHeader(unsigned value);
    char* InitializeName(const char* name, const unsigned* metadata);
    void InitializeTable(unsigned count, const char* const* names,
                         unsigned value, const unsigned* metadata);
    void InitializePairs(unsigned count, const SaveRequestPair* pairs,
                         const unsigned* metadata);
    void* DescribeDelete(int kind, const void* handle, int extra);

    unsigned SetKind1(unsigned value);
    unsigned SetKind4(unsigned first, unsigned second, unsigned third);
    unsigned SetKind8(unsigned first, unsigned second, unsigned third,
                      unsigned fourth, unsigned fifth);
    unsigned SetKind80(unsigned first, unsigned second, unsigned third,
                       unsigned fourth, unsigned fifth);
    unsigned& Total() { return payload[0]; }
    unsigned& Completed() { return payload[1]; }
    unsigned& Mark() { return payload[2]; }
    SaveFileEntry* Records() const {
        return reinterpret_cast<SaveFileEntry*>(payload[3]);
    }
    SaveFileEntry* RecordAt(unsigned index) const;
    void ReleaseRecords();

private:
    void BeginTable(unsigned count);
};

struct SaveRequestResult {
    unsigned unk_00;
    unsigned status;
    unsigned unk_08;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned char unk_14;
    unsigned char unk_15;
    unsigned char unk_16[2];
    void Reset();
};


struct SaveRequestQueue {
    SaveStorageBackend* owner;
    void* listener;
    SaveRequest requests[3];
    unsigned currentIndex;
    unsigned mode;
    unsigned activation;
    unsigned char unk_110;
    unsigned char unk_111;
    unsigned char unk_112[2];
    unsigned unk_114;
    unsigned char unk_118;
    unsigned char unk_119[3];
    SaveRequestResult result;
    unsigned char unk_134;
    unsigned char unk_135[3];

    static SaveRequestQueue* Construct(void* storage,
                                       SaveStorageBackend* owner,
                                       void* listener);
    void Destroy();
    SaveRequestQueue* Delete(unsigned flags);
    void ResetSlots();
    void* ClearEntries();
    bool Acknowledge(int value);
    unsigned* ResetStatus();
    void SetActive(unsigned flag);
    void Dispatch();
    void BeginLoadNames(unsigned header, unsigned count, const unsigned* names, unsigned value);
    void BeginLoadPairs(unsigned header, unsigned count, const unsigned* pairs);
    void PostLoad(unsigned name, unsigned second, unsigned third, unsigned value, unsigned extra);
    void PostFind(unsigned name, unsigned extra);
    void PostPreparation(unsigned first, unsigned second, unsigned third);
    void PostSave(unsigned first, unsigned second, unsigned third, unsigned fourth, unsigned fifth);
    void PostDelete(int kind, const void* handle, int extra);
    void PostAutosave(unsigned first, unsigned second, unsigned third, unsigned fourth, unsigned fifth);
    void BeginStatus(unsigned value);
    void Complete(int outcome, int code, void* block);
    unsigned QueryCommandFlags(const void* command, unsigned& stamp);

    // The legacy cursor can address the word at +0x104 as a slot kind.
    // Keep this arithmetic outside C++ array indexing, including unsigned wrap.
    SaveRequest* RequestAt(unsigned index);
    unsigned& KindAt(unsigned index);
    void ClearOperationFlags();
    void ResetFindListener();
    void Idle();
    void Abort(int code);
    void Confirm(int outcome, int code);
    void Continue();

private:
    friend struct StorageNotificationEntries;
    void QueryCommandFlagsBorrowed(const void* volatile* commandCell,
                                  StorageNotificationFrame* registers);
    SaveRequest* SelectAdmissionSlot(bool& started);
    void FinishAdmission(bool started);
    void RewindPendingIfIdle();
};

static_assert(sizeof(SaveFileEntry) == 0x60);
static_assert(offsetof(SaveFileEntry, unk_40) == 0x40);
static_assert(offsetof(SaveFileEntry, unk_44) == 0x44);
static_assert(offsetof(SaveFileEntry, unk_48) == 0x48);
static_assert(offsetof(SaveFileEntry, metadata) == 0x4c);
static_assert(offsetof(SaveFileEntry, selected) == 0x5c);
static_assert(sizeof(SaveRequest) == 0x54);
static_assert(offsetof(SaveRequest, payload) == 4);
static_assert(sizeof(SaveRequestResult) == 0x18);
static_assert(offsetof(SaveRequestResult, status) == 4);
static_assert(offsetof(SaveRequestResult, unk_14) == 0x14);
static_assert(offsetof(SaveRequestResult, unk_15) == 0x15);
static_assert(offsetof(SaveRequestQueue, requests) == 8);
static_assert(offsetof(SaveRequestQueue, currentIndex) == 0x104);
static_assert(offsetof(SaveRequestQueue, mode) == 0x108);
static_assert(offsetof(SaveRequestQueue, activation) == 0x10c);
static_assert(offsetof(SaveRequestQueue, unk_110) == 0x110);
static_assert(offsetof(SaveRequestQueue, unk_111) == 0x111);
static_assert(offsetof(SaveRequestQueue, unk_114) == 0x114);
static_assert(offsetof(SaveRequestQueue, unk_118) == 0x118);
static_assert(offsetof(SaveRequestQueue, result) == 0x11c);
static_assert(offsetof(SaveRequestQueue, unk_134) == 0x134);
static_assert(sizeof(SaveRequestQueue) == 0x138);

}  // namespace nfs::save
