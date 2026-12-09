#include "game/frontend/text/fewidestring.h"
#include "core/hook.h"

namespace nfs::frontend {
void WideCopy_5b37c0(unsigned short* destination, const unsigned short* source);

namespace {
unsigned WideLength(const unsigned short* text) {
    auto* const units = static_cast<const volatile unsigned short*>(text);
    unsigned length = 0;
    while (units[length] != 0) {
        ++length;
    }
    return length;
}

unsigned ByteLength(const char* text) {
    auto* const bytes = static_cast<const volatile char*>(text);
    unsigned length = 0;
    while (bytes[length] != 0) {
        ++length;
    }
    return length;
}

unsigned short* AtUnit(unsigned short* buffer, unsigned index) {
    return reinterpret_cast<unsigned short*>(
        reinterpret_cast<unsigned>(buffer) + index * 2u);
}
}  // namespace

FEWideString* FEWideString::AppendHolder(const unsigned short* const* source) {
    NativeWord word = reinterpret_cast<unsigned>(source);
    return AppendHolderBorrowed(&word);
}

FEWideString* FEWideString::AppendHolderBorrowed(const volatile NativeWord* sourceCell) {
    auto* const fields = static_cast<volatile FEWideString*>(this);
    const unsigned short* const held = fields->buffer;
    if (held == nullptr) {
        return AssignHolder(reinterpret_cast<const unsigned short* const*>(*sourceCell));
    }
    const auto* const source = reinterpret_cast<const unsigned short* const*>(*sourceCell);
    const unsigned short* const volatile* const incoming = source;
    const unsigned short* const text = *incoming;
    if (text == nullptr) {
        return this;
    }
    const unsigned added = WideLength(text);
    if (added == 0) {
        return this;
    }
    const unsigned length = WideLength(held);
    const unsigned needed = length + added + 1u;
    if (needed > fields->field_4) {
        SetLength(needed);
    }
    const unsigned short* const sourceBuffer = *incoming;
    unsigned short* const destination = fields->buffer;
    WideCopy_5b37c0(AtUnit(destination, length), sourceBuffer);
    return this;
}

FEWideString* FEWideString::AppendWide(const unsigned short* source) {
    NativeWord word = reinterpret_cast<unsigned>(source);
    return AppendWideBorrowed(&word);
}

FEWideString* FEWideString::AppendWideBorrowed(const volatile NativeWord* sourceCell) {
    auto* const fields = static_cast<volatile FEWideString*>(this);
    const unsigned short* const held = fields->buffer;
    if (held == nullptr) {
        return AssignWide(reinterpret_cast<const unsigned short*>(*sourceCell));
    }
    const auto* const source = reinterpret_cast<const unsigned short*>(*sourceCell);
    if (source == nullptr) {
        return this;
    }
    const unsigned added = WideLength(source);
    if (added == 0) {
        return this;
    }
    const unsigned length = WideLength(held);
    const unsigned needed = length + added + 1u;
    if (needed > fields->field_4) {
        SetLength(needed);
    }
    unsigned short* const destination = fields->buffer;
    WideCopy_5b37c0(AtUnit(destination, length), source);
    return this;
}

FEWideString* FEWideString::AppendNarrow(const char* source) {
    NativeWord word = reinterpret_cast<unsigned>(source);
    return AppendNarrowBorrowed(&word);
}

FEWideString* FEWideString::AppendNarrowBorrowed(const volatile NativeWord* sourceCell) {
    const char* const source = reinterpret_cast<const char*>(*sourceCell);
    auto* const fields = static_cast<volatile FEWideString*>(this);
    const unsigned short* const held = fields->buffer;
    if (held == nullptr) {
        return AssignNarrow(source);
    }
    if (source == nullptr) {
        return this;
    }
    const unsigned added = ByteLength(source);
    if (added == 0) {
        return this;
    }
    const unsigned length = WideLength(held);
    const unsigned end = length + added;
    if (end + 1u > fields->field_4) {
        SetLength(end + 1u);
    }
    // The source index and terminator position are intentionally different.
    for (unsigned index = length; index < end; ++index) {
        const char* const current = reinterpret_cast<const char*>(*sourceCell);
        const signed char character =
            static_cast<const volatile signed char*>(
                static_cast<const void*>(current))[index];
        unsigned short* const destination = fields->buffer;
        *static_cast<volatile unsigned short*>(AtUnit(destination, index)) =
            static_cast<unsigned short>(static_cast<short>(character));
    }
    unsigned short* const destination = fields->buffer;
    *static_cast<volatile unsigned short*>(AtUnit(destination, added)) = 0;
    return this;
}

FEWideString* NFS_THISCALL FEWideString::AppendHolderStorage(
    FEWideString* string, const unsigned short* const* source) {
    return string->AppendHolderBorrowed(reinterpret_cast<const volatile NativeWord*>(&source));
}

FEWideString* NFS_THISCALL FEWideString::AppendWideStorage(
    FEWideString* string, const unsigned short* source) {
    return string->AppendWideBorrowed(reinterpret_cast<const volatile NativeWord*>(&source));
}

FEWideString* NFS_THISCALL FEWideString::AppendNarrowStorage(
    FEWideString* string, const char* source) {
    return string->AppendNarrowBorrowed(reinterpret_cast<const volatile NativeWord*>(&source));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bcd60, nfs::frontend::FEWideString::AppendHolderStorage);
NFS_DIAGNOSTIC_CODE(0x005bcd60, nfs::frontend::FEWideString::AppendHolderStorage);
NFS_BIND_CODE(0x005bcde0, nfs::frontend::FEWideString::AppendWideStorage);
NFS_DIAGNOSTIC_CODE(0x005bcde0, nfs::frontend::FEWideString::AppendWideStorage);
NFS_BIND_CODE(0x005bce60, nfs::frontend::FEWideString::AppendNarrowStorage);
NFS_DIAGNOSTIC_CODE(0x005bce60, nfs::frontend::FEWideString::AppendNarrowStorage);
