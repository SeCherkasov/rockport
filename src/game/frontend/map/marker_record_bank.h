#pragma once
#include "game/frontend/legacy/marker_record.h"
#include "core/original.h"

namespace nfs::frontend {

struct alignas(4) MarkerRecordBankStorage {
    FEMarkerRecord primary[63];
    FEMarkerRecord secondary[6];
    unsigned secondaryCount;
    unsigned reserved[2];
};
static_assert(offsetof(MarkerRecordBankStorage, primary) == 0);
static_assert(offsetof(MarkerRecordBankStorage, secondary) == 0x2f4);
static_assert(offsetof(MarkerRecordBankStorage, secondaryCount) == 0x33c);
static_assert(sizeof(MarkerRecordBankStorage) == 0x348);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MarkerRecordBankStorage careerMarkerRecordStorage;
#endif

inline MarkerRecordBankStorage& CareerMarkerRecords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return careerMarkerRecordStorage;
#else
    return *reinterpret_cast<MarkerRecordBankStorage*>(0x0091d928u);
#endif
}

inline Address CareerMarkerRecordAddress() {
    return reinterpret_cast<Address>(&CareerMarkerRecords());
}

// Borrows the packed primary/secondary marker tables; it does not allocate them.
class MarkerRecordBank {
public:
    explicit MarkerRecordBank(void* storage) : storage_(storage) {}
    static void InitializeStartup();
    struct ReadReply { unsigned eax, ecx, edx; };
    static_assert(sizeof(ReadReply) == 12);
    static_assert(offsetof(ReadReply, ecx) == 4);
    static_assert(offsetof(ReadReply, edx) == 8);
    ReadReply ReadSecondaryBorrowed(unsigned index, unsigned* const volatile& first,
                                   unsigned* const volatile& second);
    unsigned InsertSecondaryBorrowed(const volatile unsigned& first, const volatile unsigned& second);
    void* Clear(unsigned first, unsigned second);
    void* ReleasePart(unsigned code);
    void* ReleaseCategory(unsigned category);
    unsigned ContainsWord(unsigned first, unsigned second) const;
    void ReadSecondary(unsigned index, unsigned* first, unsigned* second);
    unsigned InsertSecondary(unsigned first, unsigned second);
    bool Contains(unsigned first, unsigned second) const;
    void* CopyOut(void* destination) const;
    void* CopyIn(void* source);
private:
    volatile FEMarkerRecord& Primary(unsigned index) const;
    volatile FEMarkerRecord& Secondary(unsigned index) const;
    void* storage_;
};
namespace marker_bank_entries {
__attribute__((naked)) unsigned NFS_THISCALL Read(void*, unsigned, unsigned*, unsigned*) asm("nfs_marker_bank_read");
void ReadBody(void*, const volatile unsigned*, MarkerRecordBank::ReadReply*) asm("nfs_marker_bank_read_body");
__attribute__((naked)) unsigned NFS_THISCALL Insert(void*, unsigned, unsigned) asm("nfs_marker_bank_insert");
unsigned InsertBody(void*, const volatile unsigned*) asm("nfs_marker_bank_insert_body");
void* NFS_THISCALL Clear(void*, unsigned, unsigned);
void* NFS_THISCALL ReleasePart(void*, unsigned);
void* NFS_THISCALL ReleaseCategory(void*, unsigned);
unsigned NFS_THISCALL Contains(void*, unsigned, unsigned);
void* NFS_THISCALL CopyOut(void*, void*);
void* NFS_THISCALL CopyIn(void*, void*);
}
}
