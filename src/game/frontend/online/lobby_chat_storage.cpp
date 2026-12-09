#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/online/lobby_chat_dialog.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* Copy(char* dst, const char* src);
char* CopyN(char* dst, const char* src, unsigned count);
}
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
void NFS_THISCALL LinkThenSettle_5922b0(void* self, void* item);

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Allocate the node and item storage through the existing runtime allocator.
inline void* New(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// ds:0x0091CADC is the frontend's screen stack; every screen in this band
// reaches it through this one word, and it is the operand of the `mov ecx`
// that precedes each of these calls.
inline void* ScreenStack() {
    return NFS_OBJ(publishedFrontendController);
}

// Look up the named screen, then find its collection by the supplied key.
void* ResolveCollection(const char* name, unsigned collection) {
    if (name == nullptr) {
        return nullptr;
    }
    void* node = ::nfs::frontend::LookupName(ScreenStack(), name);
    if (node == nullptr) {
        return nullptr;
    }
    return ::nfs::frontend::FindByMatcher(
        node, reinterpret_cast<const void*>(collection));
}

}  // namespace

// 0x005143A0: evict whole lines, append the borrowed run, then update counters.
void NFS_THISCALL LobbyChatDialog::AppendMessageLine(
    LobbyChatDialog* self, const char* text, int count) {
    char* const base = static_cast<char*>(static_cast<void*>(self)) + 0x154;
    const char* scan = base;
    while (*scan != '\0') {
        scan = ::nfs::Opaque(scan + 1);
    }
    int length = static_cast<int>(scan - base);

    char* start = base;
    while (length + count + 1 >= 0x1000) {
        while (*start != '\n') {
            ++start;
            --length;
        }
        ++start;
        --length;
        --At<int>(self, 0x1168);
    }

    if (start != base) {
        ::nfs::str::Copy(base, start);
    }
    ::nfs::str::CopyN(base + length, text, static_cast<unsigned>(count));
    base[length + count] = '\n';
    base[length + count + 1] = '\0';

    const int lines = At<int>(self, 0x1168) + 1;
    At<int>(self, 0x1168) = lines;
    int top = At<int>(self, 0x1164);
    if (top > 0xc) {
        ++top;
        At<int>(self, 0x1164) = top;
        if (top > lines) {
            At<int>(self, 0x1164) = lines;
        }
    }
}


// 0x00540D60: construct and link the screen's one-item option list.
void NFS_THISCALL LobbyChatDialog::BuildMessageOptionList(
    LobbyChatDialog* self) {
    void* node = New(0x2c);
    if (node != nullptr) {
        At<unsigned>(node, 0x00) = NFS_AT(rdata_0089D344, 0x4);   // vtable
        At<void*>(node, 0x0c) = Bytes(node, 0x0c);  // empty circular list
        At<void*>(node, 0x10) = Bytes(node, 0x0c);
        At<unsigned>(node, 0x14) = 0;
        At<unsigned>(node, 0x18) = 0;
        At<unsigned>(node, 0x1c) = 0;
        At<unsigned>(node, 0x20) = 0;
        At<unsigned>(node, 0x24) = 0;
        At<unsigned char>(node, 0x28) = 1;
    }

    void* record = nullptr;
    const char* owner = At<const char*>(self, 0x10);
    if (owner != nullptr) {
        void* found = ResolveCollection(owner, 0x6d851451u);
        if (found != nullptr && At<int>(found, 0x18) == 2) {
            record = found;
        }
    }

    void* item = New(0x10);
    if (item != nullptr) {
        ::nfs::StoreWord<unsigned>(item, 0x00, NFS_AT(rdata_0089C2BC));  // vtable
        At<void*>(item, 0x0c) = record;
        // The list links live at +4/+8 of the allocation, so the original
        // carries the node by the address of its link pair, not by its base.
        item = Bytes(item, 4);
    }

    void* head = Bytes(node, 0x0c);
    void* previous = At<void*>(node, 0x10);
    At<void*>(previous, 0) = item;
    At<void*>(head, 4) = item;
    At<void*>(item, 0) = head;
    At<void*>(item, 4) = previous;

    ::nfs::frontend::LinkThenSettle_5922b0(Bytes(self, 0x44), node);
    // 0x0089DFA0 is " " -- a format with no conversions, which is how the
    // original clears the field rather than removing it.
    ::nfs::frontend::FormatPackageText(
        At<void*>(self, 0x10), 0x6d851451u,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089DFA0)));
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x005143a0, nfs::frontend::LobbyChatDialog::AppendMessageLine);
NFS_DIAGNOSTIC_CODE(0x005143a0, nfs::frontend::LobbyChatDialog::AppendMessageLine);
NFS_BIND_CODE(0x00540d60, nfs::frontend::LobbyChatDialog::BuildMessageOptionList);
NFS_DIAGNOSTIC_CODE(0x00540d60, nfs::frontend::LobbyChatDialog::BuildMessageOptionList);
