#pragma once
#include <cstddef>
namespace nfs::memory {
// Copy accepts overlapping regions and returns the destination. Its direction
// uses unsigned addresses, matching the data ABI.
// Compares exactly count bytes by unsigned order; returns -1, 0 or 1.
// Zero count reads neither pointer.
int Compare(const void* left, const void* right, unsigned count);
void* Copy(void* destination, const void* source, unsigned count);
// Always forward: whole DWORD loads/stores, then the remaining bytes.
// Partial overlap observes this transfer width; returns the original byte count.
unsigned __attribute__((noipa)) CopyForward(
    void* destination, const void* source, unsigned count);
void* Fill(void* destination, int value, unsigned count);
// Overlap-safe game byte move; retains its signed 32-bit distance contract.
void MoveBytes(void* destination, const void* source, unsigned count);
// The native byte scan updates its actual cursor/count arguments. These
// borrowed words can overlap the inspected bytes and must stay observable.
struct __attribute__((may_alias)) ByteEqualityArguments {
    volatile unsigned cursor;
    volatile unsigned value;
    volatile unsigned remaining;
};
static_assert(sizeof(ByteEqualityArguments) == 12);
static_assert(offsetof(ByteEqualityArguments, value) == 4);
static_assert(offsetof(ByteEqualityArguments, remaining) == 8);
int AllBytesEqual(ByteEqualityArguments& arguments);
}
