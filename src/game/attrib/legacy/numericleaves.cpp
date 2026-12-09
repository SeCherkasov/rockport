#include "game/math/vectors/vector_normalization.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sim {
}  // namespace nfs::sim



// Three small numeric bodies that the attribute band reaches.  Nothing joins
// them but their size and the fact that every one of them answers on the
// register stack, which is where the care goes: each is a place where the
// width of the answer, and where exactly the original rounds, is the whole of
// the difference between right and nearly right.

namespace nfs::attrib {
namespace {

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00890968 holds 0.0f and 0x0089096C holds 1.0f -- both read out of the
// image rather than assumed.  They are read from the cells at the point the
// original reads them, not hoisted into a constant, because that is what keeps
// our loads where its loads are.
inline constexpr auto kZeroCell = NFS_DATA_LOCATION(sharedFloatZero);
inline constexpr auto kOneCell = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);


}  // namespace

// --------------------------------------------------------------- 0x005C8150
//
// cdecl, one stack argument, bare `ret`.  Rounding up, written the way MSVC
// wrote it before SSE: truncate toward zero through _ftol, put the integer
// back on the stack with `fild`, and add one if the truncation came out below
// the argument.
//
// The comparison at 0x005C8164 is `test ah,0x5` with `jp`.  The mask takes C0
// and C2, so "greater", "equal" and "unordered" all share one parity and jump
// past the add together; only a strict, ordered less-than falls through.  A
// NaN argument therefore comes back as whatever _ftol made of it with nothing
// added, which is what `truncated < value` says in C++ as well.
//
// The answer is `long double` and not `float`.  Both of its paths end on the
// register stack at full width -- `fild` on one, `fadd` on the other -- and
// the original rounds neither; declaring `float` would put an `fstps`/`flds`
// pair in front of the return that the original does not have.
long double CeilThroughFtol_5c8150(float value) {
    const long double truncated =
        static_cast<long double>(::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(value)));
    if (truncated < value) {
        return truncated + Global<const float>(NFS_LOCATION_ADDRESS(kOneCell));
    }
    return truncated;
}

// --------------------------------------------------------------- 0x006ED550
//
// cdecl, one stack argument, bare `ret`, answer in st(0).
//
// A question put to whatever the global at 0x009885E0 holds, and the refusal
// in front of it is the body: when the global is null nothing is called and
// the answer is the 0.0f at 0x00890968.  The pointer is the value of the
// global, not its address -- 0x006ED550 opens with `mov ecx,DWORD PTR
// ds:0x9885E0` and calls on it -- so the load is a dereference and the object
// arrives in ecx, thiscall.
//
// 0x006ECE90 is still the game's.  It ends with a `ret 0x4` after choosing
// between a value it reloaded out of a four-byte slot and one that came off a
// square root, so its answer is narrow on one path and wide on the other; the
// signature here says `long double` so that we add no rounding of our own to
// either.
long double Sim_DistanceToCamera(const void* point) {
    void* const holder = Global<void*>(NFS_AT(bss_009885E0));
    if (holder == nullptr) {
        return Global<const float>(NFS_LOCATION_ADDRESS(kZeroCell));
    }

    using QueryFn = long double NFS_THISCALL(void* self, const void* point);
    return ::nfs::CodeAt<QueryFn>(0x006ece90u)(holder, point);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c8150, nfs::attrib::CeilThroughFtol_5c8150);
NFS_DIAGNOSTIC_CODE(0x005c8150, nfs::attrib::CeilThroughFtol_5c8150);
NFS_BIND_CODE(0x005c5c70, nfs::attrib::CeilThroughFtol_5c8150);
NFS_DIAGNOSTIC_CODE(0x005c5c70, nfs::attrib::CeilThroughFtol_5c8150);  // близнец, make twins
NFS_BIND_CODE(0x004884a0, nfs::attrib::Normalise4_4884a0);
NFS_DIAGNOSTIC_CODE(0x004884a0, nfs::attrib::Normalise4_4884a0);
NFS_BIND_CODE(0x006ed550, nfs::attrib::Sim_DistanceToCamera);
NFS_DIAGNOSTIC_CODE(0x006ed550, nfs::attrib::Sim_DistanceToCamera);
