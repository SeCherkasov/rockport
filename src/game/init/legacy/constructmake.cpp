#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::init {
}  // namespace nfs::init
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str



namespace nfs::init {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00659170, 142 bytes. Writes one report line per resource file of the
// given owner (+0x0C) in the list at 0x009259A4: the name at +0x1C and the
// sum of the chunk sizes of its image (+0x3C, +0x40 bytes; each chunk is
// an eight-byte header whose second word is the payload size) in kilobytes,
// formatted with "    %-40s  Size = %dK\r\n" (0x008A8C14) into the buffer
// at 0x00925F40 and written with bFile::Write (0x0064D7F0, thiscall, ret
// 0x8). Cdecl, bare ret.
void Report_659170(int owner, void* file) {
    using FormatFn = int(char* out, const char* format, ...);
    using LengthFn = int(const char* text);
    using WriteFn = void NFS_THISCALL(void* file, const char* data, int size);
    char* const line = &NFS_OBJ(bss_00925F40, .text[0]);
    const unsigned sentinel = NFS_AT(bss_009259A4);
    for (char* node = Global<char*>(NFS_AT(bss_009259A4, __builtin_offsetof(::nfs::copy::Bss_009259A4, field_04)));
         reinterpret_cast<unsigned>(node) != sentinel;
         node = At<char*>(node, 0x4u)) {
        if (At<int>(node, 0xcu) != owner) {
            continue;
        }
        int total = 0;
        const char* chunk = At<const char*>(node, 0x3cu);
        if (chunk != nullptr) {
            const char* const end = chunk + At<int>(node, 0x40u);
            while (chunk != end) {
                const int size = *reinterpret_cast<const int*>(chunk + 4);
                chunk += size + 8;
                total += size;
            }
        }
        ::nfs::Named<FormatFn>(&::nfs::str::Format)(
            line, reinterpret_cast<const char*>(NFS_AT(rdata_008A8C14)),
            At<const char*>(node, 0x1cu), total / 1024);
        const int length = ::nfs::CodeAt<LengthFn>(0x00460c50u)(line);
        ::nfs::CodeAt<WriteFn>(0x0064d7f0u)(file, line, length);
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00659170, nfs::init::Report_659170);
NFS_DIAGNOSTIC_CODE(0x00659170, nfs::init::Report_659170);
