#pragma once

#include <cstddef>

namespace nfs::attrib {


// Array of values. The data follows the header, but the start is shifted
// another 8 bytes if the high bit is set in flags.
struct Array {
    unsigned short capacity;     // +0x00  elements the storage was sized for.
                                 //        Two things say so and neither is a
                                 //        guess: ArrayResize refuses a count
                                 //        above it, and ArrayFreeStorage works
                                 //        the block size out as capacity times
                                 //        the stride
    unsigned short count;        // +0x02  elements in use
    unsigned short element_size; // +0x04  zero means the elements are ready pointers
    unsigned short flags;        // +0x06

    Array* Construct(unsigned elementSize, unsigned count, unsigned capacity,
                     unsigned typeFlags, bool shiftData);
    void SetElement(unsigned index, const void* value);
    // Copies through handler slot 1; returns the legacy EAX word.
    unsigned CopyElement(unsigned index, const void* value);
    void DestroyElements();
    Array* AssignFrom(const Array* source);
    bool Resize(unsigned count);
    void* ElementPointer(unsigned index);
    unsigned Count() const;
    static void ReleaseStorage(Array* array);
    static Array* Delete(Array* array, unsigned flags);
    static Array* InitializeByType(Array* destination, unsigned typeKey,
                                   unsigned count, unsigned capacity);
    static Array* Create(unsigned typeKey, unsigned count);
};

// The high bit of Array::flags shifts the data along by another eight bytes.
// The fifteen bits under it are the index of the array's value type in the
// database's table of them — the same number an Entry keeps in type_index.
// They are not written when the array is created but patched in afterwards,
// by the loop at the end of CollectionConstructFromData, which is also where
// the mask that preserves the high bit is written out.
inline constexpr unsigned short kArrayFlagShiftData = 0x8000;
inline constexpr unsigned short kArrayTypeIndexMask = 0x7fff;
inline constexpr unsigned kArrayHeaderSize = 8;

static_assert(offsetof(Array, count) == 0x02);
static_assert(offsetof(Array, element_size) == 0x04);
static_assert(offsetof(Array, flags) == 0x06);
static_assert(sizeof(Array) == kArrayHeaderSize);

}  // namespace nfs::attrib
