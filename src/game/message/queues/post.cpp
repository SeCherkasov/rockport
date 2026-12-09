#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::message {
void* NFS_THISCALL RecordBlob_62ba50(void* self, void* source, unsigned tag);
}  // namespace nfs::message



namespace nfs::message {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00654AF0, 95 bytes. The stack word goes to +0x4; a 0x10 record from
// the frame arena (0x00627400, cdecl) is built by 0x0062BA50 (thiscall,
// `ret 0x8`: this, then the word, passed as a by-value object) and its
// answer is returned; null when the arena gave nothing. The EH frame only
// unwinds. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Post_654af0(void* self, unsigned word) {
    At<unsigned>(self, 0x4) = word;
    void* const entry = ::nfs::memory::BumpAllocate(0x10u);
    if (entry == nullptr) {
        return nullptr;
    }
    return ::nfs::message::RecordBlob_62ba50(entry, self, word);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00654af0, nfs::message::Post_654af0);
NFS_DIAGNOSTIC_CODE(0x00654af0, nfs::message::Post_654af0);
