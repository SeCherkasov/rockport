#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// Bind, Layout, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
// 0x006269B0, Attrib::DefaultDataArea: cdecl, one word.
using Default402610Fn = void*(unsigned size);

}  // namespace

// 0x00402610, 30 bytes. Fills a null +0x8 with the default data area for
// `size` (0x006269B0); the original leaves the word at +0x8 in eax on
// both paths. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Layout_402610(void* self, unsigned size) {
    void* value = At<void*>(self, 0x8);
    if (value == nullptr) {
        value = ::nfs::Named<Default402610Fn>(&::nfs::attrib::DefaultValuePtr)(size);
        At<void*>(self, 0x8) = value;
    }
    return value;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
// Slot +0x78 of the second argument of 0x00407B80: thiscall, one stack
// word, answer on the x87 stack.
using Value407b80Fn = long double NFS_THISCALL(void* self, unsigned key);

}  // namespace

// 0x00407B80, 28 bytes. Stores `key` at +0x0 and, at +0x4, the answer of
// slot +0x78 of `source` for that key rounded to float (`fstp DWORD` at
// 0x00407B93). Answers `this`. Thiscall, two stack words, `ret 0x8`.
void* NFS_THISCALL Bind_407b80(void* self, unsigned key, void* source) {
    At<unsigned>(self, 0x0) = key;
    const long double value = Slot<Value407b80Fn>(source, 0x78)(source, key);
    At<float>(self, 0x4) = static_cast<float>(value);
    return self;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00402610, nfs::ai::Layout_402610);
NFS_DIAGNOSTIC_CODE(0x00402610, nfs::ai::Layout_402610);
NFS_BIND_CODE(0x00407b80, nfs::ai::Bind_407b80);
NFS_DIAGNOSTIC_CODE(0x00407b80, nfs::ai::Bind_407b80);
