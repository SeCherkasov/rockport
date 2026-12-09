#include "game/memory/runtime_memory.h"
#include "game/race/parameters/packed_race_number.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void MarkSubtree(void* node);
void Teardown_57eca0();
}  // namespace nfs::frontend
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::sweep09 {
}  // namespace nfs::sweep09
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::shape34 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape34

namespace nfs::sweep48 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using OperatorDeleteFn = int (void* block);

inline void Delete(void* block) {
    ::nfs::memory::runtime::Release(block);
}

}  // namespace

namespace {

// Where an original stores its x87 answer to a 4-byte slot and loads it back
// before truncating, the narrowing to float is part of the answer. GCC on
// i386 is free to keep the extended value in st(0), so the round trip through
// memory is spelt out. Arithmetic that never leaves st(0) is written in
// `long double`, which on this target is exactly the 80-bit x87 format.
inline float NarrowToFloat(long double value) {
    float narrowed = static_cast<float>(value);
    __asm__("" : "+m"(narrowed));
    return narrowed;
}

}  // namespace

// ---------------------------------------------------------------------
// 0x00544B10 -- the word at +0 over what 0x00527D40 answers. The numerator is
// narrowed to a 4-byte slot before the divide, the denominator is not, and
// the quotient is left in st(0) for the caller.
// ---------------------------------------------------------------------
long double NFS_THISCALL Fraction_544b10(void* self) {
    using CountFn = unsigned ();  // ret
    const float numerator =
        NarrowToFloat(static_cast<long double>(At<unsigned short>(self, 0)));
    const int denominator = ::nfs::race::PackedRaceNumber::RatioScale();
    return static_cast<long double>(numerator) /
                              static_cast<long double>(denominator);
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x00544b10, nfs::sweep48::Fraction_544b10);
NFS_DIAGNOSTIC_CODE(0x00544b10, nfs::sweep48::Fraction_544b10);
