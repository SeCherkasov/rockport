#pragma once

// A compiler barrier for an address the game names.
//
// At -O3 GCC knows the value of a literal address and folds it into every use.
// A walk over a fixed-size table becomes a run of absolute addresses, one per
// unrolled step; a bound written `p < end` becomes `p <= end - 1`; a small set
// of possible indices becomes a literal base per arm. The original names only
// the base and the two ends, so `make consts` then finds addresses in our code
// that the image never mentions -- and the same folding is what hides a base
// that is off by four, which no other check sees and which in the game is a
// write into .rdata.
//
// Passing the value through an empty asm makes the compiler forget it. No
// instruction is emitted for the barrier itself.

namespace nfs {

template <typename T>
inline T Opaque(T value) {
    __asm__("" : "+r"(value));
    return value;
}

// A value the original computes and never uses: the loop that computes it
// has to stay, and so the value is handed to an empty asm that GCC must
// keep. `Opaque(x);` alone is not that -- its asm has an output nobody
// reads, and GCC deletes it together with the loop.
template <typename T>
inline void Keep(T value) {
    __asm__ __volatile__("" : : "r"(value));
}

// The same for an address written as a literal.
template <typename T = unsigned char>
inline T* OpaqueAt(unsigned address) {
    return Opaque(reinterpret_cast<T*>(address));
}

}  // namespace nfs
