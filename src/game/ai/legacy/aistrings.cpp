#include "core/hash.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"





// AssignText, CopyString, Differs, Matches and others, zAI.obj.

namespace nfs::ai {
// 0x00402480, 31 bytes. Answers whether the hash behind `key` differs
// from stringhash32 (0x005CC240) of `name`. Cdecl, two words, bare `ret`,
// answer in al.
bool Differs_402480(const unsigned* key, const char* name) {
    const unsigned hash = ::nfs::HashString_5cc240(name);
    return *key != hash;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x004024A0, 31 bytes. Answers whether stringhash32 (0x005CC240) of
// `name` equals the hash behind `key`. Cdecl, two words, bare `ret`,
// answer in al.
bool Matches_4024a0(const char* name, const unsigned* key) {
    const unsigned hash = ::nfs::HashString_5cc240(name);
    return hash == *key;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00405190, 26 bytes. Stores the name at +0x34 and its stringhash32
// (0x005CC240) at +0x38; the hash stays in eax. Thiscall, one stack word,
// `ret 0x4`.
unsigned NFS_THISCALL SetName_405190(void* self, const char* name) {
    At<const char*>(self, 0x34) = name;
    const unsigned hash = ::nfs::HashString_5cc240(name);
    At<unsigned>(self, 0x38) = hash;
    return hash;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00402480, nfs::ai::Differs_402480);
NFS_DIAGNOSTIC_CODE(0x00402480, nfs::ai::Differs_402480);
NFS_BIND_CODE(0x004024a0, nfs::ai::Matches_4024a0);
NFS_DIAGNOSTIC_CODE(0x004024a0, nfs::ai::Matches_4024a0);
NFS_BIND_CODE(0x00405190, nfs::ai::SetName_405190);
NFS_DIAGNOSTIC_CODE(0x00405190, nfs::ai::SetName_405190);
