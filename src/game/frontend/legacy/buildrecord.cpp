#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/driverinfo.h"
#include "game/frontend/legacy/rideinfo.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// BuildRecord, zWorld.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// 0x00748170. A record built out of seven arguments and a seven hundred and
// eighty-four byte template. The base at +0x08 is first given its own four
// argument start and then written over wholesale by the template, so what
// survives of that start is nothing -- the original does it in that order all
// the same, and the call has to stand because it is not only a fill.
//
// The name is copied with the game's own bounded copy and the word at +0x320
// is the template's first word read back out of the object, not out of the
// argument.
void* NFS_THISCALL DriverInfo::Build(
    DriverInfo* self, int firstFlag, int value, const void* source,
    const char* name, int fourthFlag, int fifthFlag, int sixthFlag) {
    unsigned char* const base = reinterpret_cast<unsigned char*>(self);
    unsigned char* const body = base + 0x08;

    RideInfo::Initialize(reinterpret_cast<RideInfo*>(body), 0xffffffffu, 0,
                         0, 0);

    self->field_3 = static_cast<unsigned char>(sixthFlag);
    self->field_1 = static_cast<unsigned char>(firstFlag);
    self->field_31a = static_cast<unsigned char>(fifthFlag);
    self->field_319 = static_cast<unsigned char>(fourthFlag);
    self->field_4 = value;
    self->field_0 = 0u;
    self->field_318 = 0u;
    self->field_31c = 0;

    ::nfs::CopyWords(body, source, 0xc4u);
    self->field_320 = At<unsigned>(body, 0x00);

    ::nfs::CodeAt<char*(char*, const char*, int)>(0x00460ca0u)(
        reinterpret_cast<char*>(base + 0x324), name, 0x10);

    self->field_340 = 0;
    self->field_344 = 0;
    self->field_348 = 0;
    self->field_350 = 0u;
    self->field_334 = 0u;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00748170, nfs::frontend::DriverInfo::Build);
NFS_DIAGNOSTIC_CODE(0x00748170, nfs::frontend::DriverInfo::Build);
