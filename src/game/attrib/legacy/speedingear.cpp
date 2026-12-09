#include "core/hook.h"
#include "game/car/powertrain/drivetrain_speedometer.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// Two bodies that stand three attribute handles up in front of
// Physics::Info::Speedometer and take them down again.
//
// 0x0066C610 belongs to car::DrivetrainSpeedometer and
// it wants three records: a transmission, an engine and a set of tires. Neither
// of the two bodies here is handed those. Each is handed one owner and reads
// three collection references off it, one per record:
//
//   0x07A7A3E5  through the bind at 0x004AB5D0  -> transmission
//   0xF1F5FBC7  through the bind at 0x004AB2C0  -> engine
//   0xBD38D1CA  through the bind at 0x00407510  -> tires
//
// The first of the three hashes is the one the head of attrib.h uses as its
// worked example. All three lookups fall back on Attrib_DefaultValuePtr(0xC),
// which is the size of a CollectionRef, so none of them can answer nothing and
// none of the three reads is guarded. Each bind is one of the generated
// per-class initialisers attrib/bind.cpp restores as HandleBind<...>, and each
// leaves the record address in the handle's `base` at +0x08 -- which is where
// the speedometer reads all three of them.
//
// What separates the two is the fourth argument, the engine speed:
//
//   * 0x0066C760 does not take one. It reads the word at +0x58 of the engine
//     record it has just bound -- the red line, which is what
//     attrib/speedometer.cpp calls that field -- so the answer is the speed
//     the car would show at the top of the rev range in the gear it is given;
//   * 0x00673690 takes one from its caller and hands it straight on.
//
// Both push SIX words at the speedometer and clean twenty-four bytes off the
// stack afterwards, while the body of 0x0066C610 reads only five. The sixth is
// the tunings pointer the reference sources give Speedometer and the retail PC
// build of it never looks at; see the head of attrib/speedometer.cpp. It is
// pushed here all the same, so that the stack the call leaves behind is the
// one the original left.
//
// The answer is a float and it is narrow: the speedometer hands back a value
// still eighty bits wide on the register stack, and both bodies round it into
// a four-byte frame slot at 0x0066C834 / 0x00673761 before the three handles
// come down, then load those same four bytes back at 0x0066C868 / 0x00673795.
// The slot is `volatile` here for the reason docs/RULES.md gives: naming the type
// does not round anything at -O3.
//
// The three words that pass through untouched -- the engine speed, the gear
// and the tunings pointer -- are moved by the original with `mov` and never
// through the coprocessor, so they are carried here as words. A float
// parameter would have GCC copy the engine speed with `flds`/`fstps`, and that
// turns a signalling not-a-number into a quiet one; the bits the original
// moves are the bits it moved.
//
// Both are cdecl -- bare `ret` at 0x0066C879 and 0x006737A6 -- and neither
// takes anything off the stack. The SEH frames are the cleanup for the three
// handles and are not reproduced, the way rangesamples.cpp does not reproduce
// its own.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00454810 Attrib_GetValuePtr -- thiscall, two stack arguments, `ret 0x8`.
// Ours since attrib/attrib.cpp, hence CodeAt.

// 0x006269B0 Attrib_DefaultValuePtr -- cdecl, one argument, bare `ret`. Ours
// since attrib/defaults.cpp, hence CodeAt.
using DefaultValueFn = void*(unsigned width);

// The three generated binds. All three are thiscall with twelve bytes of stack
// arguments (`ret 0xC`) and all three are ours since attrib/bind.cpp, so they
// are reached with CodeAt and not OriginalAt.
using BindFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                              void* source, unsigned third,
                                              void* fourth);

// One reference read off the owner and bound onto a handle. The fallback is
// twelve bytes wide because a CollectionRef is, so it never answers nothing.
void BindRecord(CollectionHandle* handle, void* owner, unsigned key,
                unsigned bind) {
    void* value = static_cast<const CollectionHandle*>(owner)->ValuePointer(key, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(0xcu);
    }
    ::nfs::CodeAt<BindFn>(bind)(handle, value, 0u, nullptr);
}

// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments, bare `ret`.
// Ours since attrib/handle.cpp.
using ReleaseHandleFn = void NFS_THISCALL(CollectionHandle* handle);

void Release(CollectionHandle* handle) {
    ::nfs::Named<ReleaseHandleFn>(&::nfs::attrib::HandleRelease)(handle);
}

}  // namespace

// 0x0066C760, 282 bytes, cdecl with two stack arguments, bare `ret`.
float TopSpeedInGear_66c760(void* owner, unsigned gear, void* tunings) {
    CollectionHandle transmission;
    BindRecord(&transmission, owner, 0x07a7a3e5u, CodeAddress(0x004ab5d0u));

    CollectionHandle engine;
    BindRecord(&engine, owner, 0xf1f5fbc7u, CodeAddress(0x004ab2c0u));

    CollectionHandle tires;
    BindRecord(&tires, owner, 0xbd38d1cau, CodeAddress(0x00407510u));

    // The red line, taken off the engine record the handle now points at --
    // `mov edx,[esp+0xc]; mov eax,[edx+0x58]` at 0x0066C80D.
    const unsigned red_line = At<unsigned>(At<void*>(&engine, 0x08u), 0x58u);

    volatile float slot = static_cast<float>(
        ::nfs::car::DrivetrainSpeedometer::Read(&transmission, &engine,
            &tires, red_line, gear, reinterpret_cast<unsigned>(tunings)));

    Release(&tires);
    Release(&engine);
    Release(&transmission);
    return slot;
}

// 0x00673690, 279 bytes, cdecl with three stack arguments, bare `ret`.
float SpeedAtRpm_673690(void* owner, unsigned rpm, unsigned gear,
                        void* tunings) {
    CollectionHandle transmission;
    BindRecord(&transmission, owner, 0x07a7a3e5u, CodeAddress(0x004ab5d0u));

    CollectionHandle engine;
    BindRecord(&engine, owner, 0xf1f5fbc7u, CodeAddress(0x004ab2c0u));

    CollectionHandle tires;
    BindRecord(&tires, owner, 0xbd38d1cau, CodeAddress(0x00407510u));

    volatile float slot = static_cast<float>(
        ::nfs::car::DrivetrainSpeedometer::Read(&transmission, &engine,
            &tires, rpm, gear, reinterpret_cast<unsigned>(tunings)));

    Release(&tires);
    Release(&engine);
    Release(&transmission);
    return slot;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066c760, nfs::attrib::TopSpeedInGear_66c760);
NFS_DIAGNOSTIC_CODE(0x0066c760, nfs::attrib::TopSpeedInGear_66c760);
NFS_BIND_CODE(0x00673690, nfs::attrib::SpeedAtRpm_673690);
NFS_DIAGNOSTIC_CODE(0x00673690, nfs::attrib::SpeedAtRpm_673690);
