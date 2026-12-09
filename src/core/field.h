#pragma once

// Writing a field as a raw word where the code around it reads the same field
// as a float.
//
// The original stores a bit pattern -- `mov [ecx+0xd0],edx` with edx zeroed,
// or an immediate like 0x42340000 -- and the instructions after it load the
// same four bytes onto the register stack. Written the obvious way, that is
// `At<unsigned>(p, off) = bits;` followed by `At<float>(p, off)`, which is two
// different types at one address. Strict aliasing lets GCC assume the store
// cannot have touched what the load reads, and at -O3 it does exactly that:
// the load keeps whatever the field held before the store.
//
// Nothing warns. The stand caught the first one -- SettleSmallValue answering
// 2 where the original answers 1, because the clearing above it was written as
// a word and read back as a float -- and `make types` finds the rest.
//
// StoreWord goes through memcpy, which is a byte copy of the object rather
// than an access through a type, so every later load has to see it. The bits
// that land are the same bits; only the compiler's licence changes.

namespace nfs {

template <class T>
inline void StoreWord(void* base, unsigned offset, T value) {
    static_assert(sizeof(T) == 4, "the game stores these fields a word at a time");
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

// The same for a global, where the address is the place and there is no base
// to offset from.
template <class T>
inline void StoreWordAt(unsigned address, T value) {
    StoreWord(reinterpret_cast<void*>(address), 0, value);
}

}  // namespace nfs
