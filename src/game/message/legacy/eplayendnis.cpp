#include "game/message/events/arena.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// EPlayEndNIS, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The text-event constructor shape: +0x4 takes 0x10 (the counter the copy
// adds to), +0x0 the vtable, and +0x8 the text copied into the arena by
// 0x00629A90 (cdecl, two words: the object, the text).
void* ConstructText_62b720(void* self, unsigned vtable, const char* text) {
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x0) = vtable;
    At<char*>(self, 0x8) = ::nfs::message::EventArena::CopyText(self, text);
    return self;
}

}  // namespace

// 0x0062F420, 87 bytes. EPlayEndNIS constructor: the text event shape
// with the vtable 0x008A7B20. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Construct_62f420(void* self, const char* text) {
    return ConstructText_62b720(self, NFS_AT(rdata_008A7B00, 0x20), text);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0062f420, nfs::init::Construct_62f420);
NFS_DIAGNOSTIC_CODE(0x0062f420, nfs::init::Construct_62f420);
