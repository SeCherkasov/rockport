#include "game/frontend/language/text_encoding.h"
#include "game/frontend/text/fewidestring.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void WideCopy_5b37c0(unsigned short* destination, const unsigned short* source);

namespace {
unsigned Length(const unsigned short* text) {
    auto* const units = static_cast<const volatile unsigned short*>(text);
    unsigned length = 0;
    while (units[length] != 0) {
        ++length;
    }
    return length;
}
}  // namespace

FEWideString* FEWideString::AssignWide(const unsigned short* source) {
    if (source == nullptr) {
        return this;
    }
    const unsigned units = Length(source) + 1u;
    auto* const fields = static_cast<volatile FEWideString*>(this);
    if (units > fields->field_4) {
        SetLength(units);
    }
    unsigned short* const destination = fields->buffer;
    WideCopy_5b37c0(destination, source);
    return this;
}

FEWideString* FEWideString::AssignHolder(const unsigned short* const* source) {
    const unsigned short* const volatile* const incoming = source;
    const unsigned short* const text = *incoming;
    if (text == nullptr) {
        return this;
    }
    const unsigned units = Length(text) + 1u;
    auto* const fields = static_cast<volatile FEWideString*>(this);
    if (units > fields->field_4) {
        SetLength(units);
    }
    const unsigned short* const sourceBuffer = *incoming;
    unsigned short* const destination = fields->buffer;
    WideCopy_5b37c0(destination, sourceBuffer);
    return this;
}

FEWideString* FEWideString::AssignNarrow(const char* source) {
    NativeWord word = reinterpret_cast<unsigned>(source);
    return AssignNarrowBorrowed(&word);
}

FEWideString* FEWideString::AssignNarrowBorrowed(const volatile NativeWord* sourceCell) {
    unsigned short wide[0x400];
    static_assert(sizeof(wide) == 0x800);
    void* const histogram =
        *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF84));
    const char* const source = reinterpret_cast<const char*>(*sourceCell);
    // Keep the accepted bounded conversion within this 0x400-word buffer.
    if (source == nullptr) {
        wide[0] = 0;
    } else if (histogram == nullptr) {
        str::WidenCopyN(reinterpret_cast<short*>(wide), source, 0x3ffu);
        wide[0x3ff] = 0;
    } else {
        language::TextEncoding::WidenInput(histogram, wide, 0x400,
                       reinterpret_cast<const unsigned char*>(source));
    }
    AssignWide(wide);
    return this;
}

FEWideString* NFS_THISCALL FEWideString::AssignHolderStorage(
    FEWideString* string, const unsigned short* const* source) {
    const unsigned short* const* const held =
        *static_cast<const unsigned short* const* const volatile*>(&source);
    return string->AssignHolder(held);
}

FEWideString* NFS_THISCALL FEWideString::AssignWideStorage(
    FEWideString* string, const unsigned short* source) {
    const unsigned short* const held =
        *static_cast<const unsigned short* const volatile*>(&source);
    return string->AssignWide(held);
}

FEWideString* NFS_THISCALL FEWideString::AssignNarrowStorage(
    FEWideString* string, const char* source) {
    return string->AssignNarrowBorrowed(reinterpret_cast<const volatile NativeWord*>(&source));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bccd0, nfs::frontend::FEWideString::AssignHolderStorage);
NFS_DIAGNOSTIC_CODE(0x005bccd0, nfs::frontend::FEWideString::AssignHolderStorage);
NFS_BIND_CODE(0x005bcd20, nfs::frontend::FEWideString::AssignWideStorage);
NFS_DIAGNOSTIC_CODE(0x005bcd20, nfs::frontend::FEWideString::AssignWideStorage);
NFS_BIND_CODE(0x0057e8c0, nfs::frontend::FEWideString::AssignNarrowStorage);
NFS_DIAGNOSTIC_CODE(0x0057e8c0, nfs::frontend::FEWideString::AssignNarrowStorage);
