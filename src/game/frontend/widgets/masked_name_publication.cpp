#include "game/frontend/legacy/class_0089ca38.h"
#include "game/frontend/widgets/festring.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str { unsigned Length(const char* text); }
namespace nfs::frontend {
namespace {
template <class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T> T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
} // namespace

// The block 0x00522570 runs twice, once per field, differing only in the word
// it stores at +0x60. The sink at 0x0091DD08 is called through slot 0 of its
// own vtable with the node as the single argument.
void Class_0089CA38::PublishNameField(void* node, unsigned tag) {
    At<unsigned>(node, 0x1c) |= 0x400000u;
    At<unsigned>(node, 0x60) = tag;
    void* const sink = Global<void*>(NFS_AT(bss_0091DD08));
    if (sink != nullptr) {
        using SinkFn = void NFS_THISCALL(void*, void*);
        (*At<SinkFn*>(At<void*>(sink, 0x0), 0x0))(sink, node);
    }
    At<unsigned>(node, 0x1c) = (At<unsigned>(node, 0x1c) & ~2u) | 0x400000u;
}

// 0x00522570. When the name at +0x4C is empty the second field is republished
// as well; when it is not, the field is given a row of asterisks as long as
// the name, then a space and a terminator. The original asks for the length
// again on every turn of the loop, and it is written that way.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Class_0089CA38::RefreshMaskedName(Class_0089CA38* row) {
    char buffer[0x10];
    void* const first = row->field_2c;
    if (first != nullptr) {
        PublishNameField(first, 0x332c0b6fu);
    }
    char* const name = reinterpret_cast<char*>(row) + 0x4c;
    if (*name == 0) {
        void* const second = row->field_30;
        if (second != nullptr) {
            PublishNameField(second, 0xbb298a80u);
        }
        return;
    }
    int filled = 0;
    if (static_cast<int>(::nfs::str::Length(name)) > 0) {
        do {
            buffer[filled] = '*';
            ++filled;
        } while (filled < static_cast<int>(::nfs::str::Length(name)));
    }
    buffer[filled] = ' ';
    buffer[filled + 1] = 0;
    ::nfs::frontend::FEString::Format(
        row->field_30, buffer);
}

} // namespace nfs::frontend

NFS_BIND_CODE(0x00522570, nfs::frontend::Class_0089CA38::RefreshMaskedName);
NFS_DIAGNOSTIC_CODE(0x00522570, nfs::frontend::Class_0089CA38::RefreshMaskedName);
