#include "core/hook.h"
#include "core/original.h"

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

inline unsigned char* Bytes(void* p) { return static_cast<unsigned char*>(p); }

}  // namespace

namespace nfs::stl {

// 0x0041DD40 -- write one 0x1c-byte record over a run of them. cdecl, three
// stack arguments, bare `ret`.
//
// It reads like a copy and is not one: the source pointer never moves. The
// original keeps it in `ecx` and rebuilds `esi` from it at the head of every
// turn (0x0041DD59 and 0x0041DD6D), so the same record is laid down `count`
// times.
//
// The count test at the top is `jbe`, unsigned, so a count of zero writes
// nothing and a negative count written by a caller would be a very long loop;
// that is the original's behaviour and it is kept.
//
// The null test on the destination sits *inside* the loop and is therefore
// only ever false on the first turn -- after `add eax,0x1c` the pointer is
// 0x1c, not null. Kept where the original has it rather than hoisted: hoisting
// it would change what a caller passing null gets, from a run of writes
// starting at 0x1c to no writes at all.
//
// The answer is the pointer left in `eax`, and it is not the destination: the
// original advances that same register once per turn and never reloads it, so
// on the way out it stands one record past the last one written. The zero-count
// path leaves the count there instead, and the count on that path is zero --
// hence `nullptr` instead of `destination`.
//
// The record is copied as three groups -- 0x0..0x8, 0xc..0x14, 0x18 -- because
// that is how the original spells it, and the groups say what the record is:
// two vectors of three and a word behind them. All seven words go through one
// type, so there is no place here for `make types` to argue about.
void* FillRecords_41dd40(void* destination, unsigned count,
                         const void* source) {
    if (count == 0) { return nullptr; }

    unsigned char* at = Bytes(destination);
    for (unsigned left = count; left != 0; --left) {
        if (at != nullptr) {
            At<unsigned>(at, 0x00u) = At<unsigned>(source, 0x00u);
            At<unsigned>(at, 0x04u) = At<unsigned>(source, 0x04u);
            At<unsigned>(at, 0x08u) = At<unsigned>(source, 0x08u);
            At<unsigned>(at, 0x0cu) = At<unsigned>(source, 0x0cu);
            At<unsigned>(at, 0x10u) = At<unsigned>(source, 0x10u);
            At<unsigned>(at, 0x14u) = At<unsigned>(source, 0x14u);
            At<unsigned>(at, 0x18u) = At<unsigned>(source, 0x18u);
        }
        at += 0x1c;
    }
    return at;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0041dd40, nfs::stl::FillRecords_41dd40);
NFS_DIAGNOSTIC_CODE(0x0041dd40, nfs::stl::FillRecords_41dd40);
