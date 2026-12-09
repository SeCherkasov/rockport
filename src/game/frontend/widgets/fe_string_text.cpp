#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/festring.h"
#include "game/net/parameters/utf8_byte_mapping.h"
#include "core/hook.h"
#include <bit>
#include "core/original.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"


namespace nfs::frontend {
int Widen_83de40(unsigned short* out, int capacity, const char* source);

namespace {
using Notify = void NFS_THISCALL(void*, void*);
}  // namespace

void FEString::SetConvertedText(const char* source) {
    const unsigned count = static_cast<unsigned>(net::Utf8ByteMapping::CountCodeUnits(source)) + 1u;
    text.SetLength(count);
    auto* const fields = static_cast<volatile FEString*>(this);
    unsigned short* const destination = fields->text.buffer;
    Widen_83de40(destination, std::bit_cast<int>(count), source);
    fields->object.flags = fields->object.flags | 0x2u;
}

void FEString::SetLabel(const char* label) {
    SetLabelBorrowed(&label);
}

void FEString::SetLabelBorrowed(const char* const volatile* incomingLabel) {
    auto* const fields = static_cast<volatile FEString*>(this);
    char* const previous = fields->label;
    ::nfs::memory::runtime::Release(previous);
    const char* const label = *incomingLabel;
    fields->label = nullptr;
    if (label != nullptr) {
        auto* const source = reinterpret_cast<const volatile unsigned char*>(label);
        unsigned length = 0;
        while (source[length] != 0) {
            ++length;
        }
        auto* const copy = static_cast<unsigned char*>(
            memory::runtime::Allocate(length + 1u));
        fields->label = reinterpret_cast<char*>(copy);
        unsigned offset = 0;
        unsigned char character;
        do {
            character = source[offset];
            static_cast<volatile unsigned char*>(copy)[offset] = character;
            ++offset;
        } while (character != 0);
    }
    const unsigned hash = str::HashUpperUnsigned(fields->label);
    const unsigned flags = fields->object.flags | 0x400000u;
    fields->labelHash = hash;
    fields->object.flags = flags;
    void* const listener =
        *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091DD08));
    if (listener != nullptr) {
        void* const table = *static_cast<void* const volatile*>(listener);
        (*static_cast<Notify* const volatile*>(table))(listener, this);
    }
}

void* FEString::SetWideText(const void* text) {
    void* const result = this->text.AssignWide(
        static_cast<const unsigned short*>(text));
    auto* const fields = static_cast<volatile FEString*>(this);
    fields->object.flags = fields->object.flags | 0x400000u;
    return result;
}

void* FEString::SetNarrowText(const void* text) {
    void* const result = this->text.AssignNarrow(static_cast<const char*>(text));
    auto* const fields = static_cast<volatile FEString*>(this);
    fields->object.flags = fields->object.flags | 0x400000u;
    return result;
}

void* NFS_THISCALL FEString::SetWideTextStorage(FEString* string, const void* text) {
    return string->SetWideText(text);
}

void* NFS_THISCALL FEString::SetNarrowTextStorage(FEString* string, const void* text) {
    return string->SetNarrowText(text);
}

void NFS_THISCALL FEString::SetLabelStorage(FEString* string, const char* label) {
    string->SetLabelBorrowed(&label);
}

void NFS_THISCALL FEString::SetConvertedTextStorage(FEString* string, const char* source) {
    string->SetConvertedText(source);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050d860, nfs::frontend::FEString::SetWideTextStorage);
NFS_DIAGNOSTIC_CODE(0x0050d860, nfs::frontend::FEString::SetWideTextStorage);
NFS_BIND_CODE(0x0050d880, nfs::frontend::FEString::SetNarrowTextStorage);
NFS_DIAGNOSTIC_CODE(0x0050d880, nfs::frontend::FEString::SetNarrowTextStorage);
NFS_BIND_CODE(0x005b2bb0, nfs::frontend::FEString::SetLabelStorage);
NFS_DIAGNOSTIC_CODE(0x005b2bb0, nfs::frontend::FEString::SetLabelStorage);
NFS_BIND_CODE(0x005bcc10, nfs::frontend::FEString::SetConvertedTextStorage);
NFS_DIAGNOSTIC_CODE(0x005bcc10, nfs::frontend::FEString::SetConvertedTextStorage);
