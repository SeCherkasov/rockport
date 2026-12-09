#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/power_special_values.h"

#include <bit>
#include <cstdint>

#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/floating_integer.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {
typedef double AliasedDouble __attribute__((may_alias));

// Read at the native comparison/publication point, including after Classify.
double Zero() {
    return *reinterpret_cast<const volatile AliasedDouble*>(NFS_AT(sharedDoubleZero));
}
double One() {
    return *reinterpret_cast<const volatile AliasedDouble*>(NFS_AT(sharedDoubleOne));
}
double Infinity() {
    return *reinterpret_cast<const volatile AliasedDouble*>(NFS_AT(data_00906EC0));
}
double DomainNaN() {
    return *reinterpret_cast<const volatile AliasedDouble*>(NFS_AT(data_00906EC8));
}
double NegativeZero() {
    return *reinterpret_cast<const volatile AliasedDouble*>(NFS_AT(data_00906EE0));
}
bool IsInfinity(double value, bool negative) {
    const auto bits = std::bit_cast<std::uint64_t>(value);
    return bits == (negative ? UINT64_C(0xfff0000000000000)
                            : UINT64_C(0x7ff0000000000000));
}
void Publish(double* result, double value) {
    *reinterpret_cast<volatile AliasedDouble*>(result) = value;
}
}  // namespace

int PowerSpecialValues::InfiniteExponent(double magnitude, bool negative,
                                         double* result) {
    if (magnitude > One()) {
        Publish(result, negative ? Zero() : Infinity());
        return 0;
    }
    if (magnitude < One()) {
        Publish(result, negative ? Infinity() : Zero());
        return 0;
    }
    // Equality and unordered comparisons share the native domain-error path.
    Publish(result, DomainNaN());
    return 1;
}

void PowerSpecialValues::InfiniteBase(double exponent, bool negative,
                                      double* result) {
    const int kind = negative ? FloatingInteger::Classify(exponent) : 0;
    if (exponent > Zero()) {
        Publish(result, negative && kind == 1 ? -Infinity() : Infinity());
    } else if (exponent < Zero()) {
        Publish(result, negative && kind == 1 ? NegativeZero() : Zero());
    } else {
        Publish(result, One());
    }
}

int PowerSpecialValues::Evaluate(double base, double exponent, double* result) {
    // Native 7CF47D..490 rounds the magnitude to a double before comparisons.
    const volatile double magnitude = base < Zero() ? -base : base;
    if (IsInfinity(exponent, false)) {
        return InfiniteExponent(magnitude, false, result);
    }
    if (IsInfinity(exponent, true)) {
        return InfiniteExponent(magnitude, true, result);
    }
    if (IsInfinity(base, false)) {
        InfiniteBase(exponent, false, result);
    } else if (IsInfinity(base, true)) {
        InfiniteBase(exponent, true, result);
    }
    // A finite base/exponent leaves the destination untouched.
    return 0;
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x007cf460, nfs::runtime::PowerSpecialValues::Evaluate);
NFS_DIAGNOSTIC_CODE(0x007cf460, nfs::runtime::PowerSpecialValues::Evaluate);
