#pragma once

#include "core/original.h"
#include "core/original_data/copy.h"

namespace nfs::copy {

// The original's shared float unity and base interface deletion table are one
// comparison record. Keep both offsets for callers that take a slot address.
struct SharedUnitAndBaseInterface {
    float unity;
    NfsCodePtr deleteCallback;

    const float& Unit() const { return unity; }
};
static_assert(sizeof(SharedUnitAndBaseInterface) == 8);
static_assert(alignof(SharedUnitAndBaseInterface) == 4);
static_assert(offsetof(SharedUnitAndBaseInterface, deleteCallback) == 4);

extern NFS_COPY_READONLY float sharedFloatZero __asm__("sharedFloatZero");
extern NFS_COPY_READONLY SharedUnitAndBaseInterface sharedUnitAndBaseInterface
    __asm__("sharedUnitAndBaseInterface");
extern NFS_COPY_READONLY float sharedDegreesPerRadian __asm__("sharedDegreesPerRadian");
extern NFS_COPY_READONLY std::uint32_t sharedZeroSentinel __asm__("sharedZeroSentinel");
extern NFS_COPY_READONLY float sharedQuarterMillisecond __asm__("sharedQuarterMillisecond");

namespace raw {
extern unsigned char sharedFloatZero[] __asm__("sharedFloatZero");
extern unsigned char sharedUnitAndBaseInterface[] __asm__("sharedUnitAndBaseInterface");
extern unsigned char sharedDegreesPerRadian[] __asm__("sharedDegreesPerRadian");
extern unsigned char sharedZeroSentinel[] __asm__("sharedZeroSentinel");
extern unsigned char sharedQuarterMillisecond[] __asm__("sharedQuarterMillisecond");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedFloatZero = 0x00890968u;
inline constexpr unsigned sharedUnitAndBaseInterface = 0x0089096cu;
inline constexpr unsigned sharedDegreesPerRadian = 0x00890974u;
inline constexpr unsigned sharedZeroSentinel = 0x00890978u;
inline constexpr unsigned sharedQuarterMillisecond = 0x00890984u;
}  // namespace at

}  // namespace nfs::copy

namespace nfs::shared {

// Keep the same address loads as the legacy expressions, including when the
// comparison program reads the original image rather than the port.
inline __attribute__((always_inline)) const float& FloatZero() {
    return *reinterpret_cast<const float*>(NFS_AT_INT(sharedFloatZero));
}
inline __attribute__((always_inline)) const float& FloatOne() {
    return *reinterpret_cast<const float*>(NFS_AT_INT(sharedUnitAndBaseInterface));
}
inline __attribute__((always_inline)) const char* EmptyText() {
    // Other callers use this same four-byte zero as an identity sentinel.
    return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}
inline __attribute__((always_inline)) unsigned BaseInterfaceTableAddress() {
    // The interface receives the address of the one-slot table, not its target.
    return NFS_AT(sharedUnitAndBaseInterface,
                  offsetof(copy::SharedUnitAndBaseInterface, deleteCallback));
}

}  // namespace nfs::shared
