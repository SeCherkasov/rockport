#pragma once
#include <cstddef>
#include <cstdint>

namespace nfs::frontend {

// 576C50 writes three DWORDs; 576C90/576ED0/58AE50 test active==1.
// The secondary records at +2F4 share this stride; their third word is cleared.
struct __attribute__((packed)) FEMarkerRecord {
    std::uint32_t key_0;
    std::uint32_t key_1;
    std::uint32_t active;
};
static_assert(sizeof(FEMarkerRecord) == 12);
static_assert(offsetof(FEMarkerRecord, key_0) == 0);
static_assert(offsetof(FEMarkerRecord, key_1) == 4);
static_assert(offsetof(FEMarkerRecord, active) == 8);

// The unchecked Read_576B50 index remains DWORD modular address arithmetic.
inline FEMarkerRecord* FEMarkerRecordBytes(const void* base, unsigned offset) {
    const auto address = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(base));
    return reinterpret_cast<FEMarkerRecord*>(address + offset);
}
inline FEMarkerRecord* FEMarkerRecordAt(const void* base, unsigned index) {
    return FEMarkerRecordBytes(base, index * 12u);
}
inline FEMarkerRecord* FEMarkerSecondaryAt(const void* base, unsigned index) {
    return FEMarkerRecordBytes(base, 0x2f4u + index * 12u);
}
}  // namespace nfs::frontend
