#include "game/frontend/text/fewidestring.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/text/fe_escape_tags.h"

namespace nfs::frontend {
void NFS_REGPARM3 FormatTagged_5b30e0(unsigned value, char* destination,
                                  const char* tag);

namespace {
using text_detail::EscapeTag;

const volatile EscapeTag* Tags() {
    return text_detail::escapeTags;
}

// The caller supplies the first-name gate, which may be captured across calls.
const volatile EscapeTag* FindTag(unsigned unit) {
    const volatile EscapeTag* entry = Tags();
    const unsigned short key = static_cast<unsigned short>(unit & 0xff01u);
    for (;;) {
        if (entry->code == key) {
            return entry;
        }
        ++entry;
        if (entry->name == nullptr) {
            return nullptr;
        }
    }
}

unsigned ByteLength(const char* text) {
    unsigned length = 0;
    while (text[length] != 0) {
        ++length;
    }
    return length;
}

volatile unsigned short* AtUnit(unsigned short* buffer, unsigned index) {
    return reinterpret_cast<volatile unsigned short*>(
        reinterpret_cast<unsigned>(buffer) + index * 2u);
}
}  // namespace

void FEWideString::ExpandTags(unsigned short* out) {
    NativeWord word = reinterpret_cast<unsigned>(out);
    ExpandTagsBorrowed(&word);
}

void FEWideString::ExpandTagsBorrowed(const volatile NativeWord* outputCell) {
    auto* const fields = static_cast<volatile FEWideString*>(this);
    const unsigned short* buffer = fields->buffer;
    if (buffer == nullptr) {
        auto* const out = reinterpret_cast<unsigned short*>(*outputCell);
        *static_cast<volatile unsigned short*>(out) = 0;
        return;
    }
    auto* const out = reinterpret_cast<unsigned short*>(*outputCell);
    char scratch[0x100];
    unsigned written = 0;
    unsigned index = 0;
    unsigned short unit = *static_cast<const volatile unsigned short*>(buffer);
    if (unit != 0) {
        for (;;) {
            if ((unit & 0x8000u) != 0) {
                const char* const firstName = Tags()->name;
                if (firstName != nullptr) {
                    const volatile EscapeTag* const entry = FindTag(unit);
                    if (entry != nullptr) {
                        const char* const tag = entry->name;
                        FormatTagged_5b30e0(unit & 0xffu, scratch, tag);
                        volatile unsigned short* cursor = AtUnit(out, written);
                        if (cursor != nullptr) {
                            unsigned copied = 0;
                            while (scratch[copied] != 0 && copied != 0xfeu) {
                                const short character =
                                    static_cast<signed char>(scratch[copied]);
                                *cursor = static_cast<unsigned short>(character);
                                cursor = reinterpret_cast<volatile unsigned short*>(
                                    reinterpret_cast<unsigned>(cursor) + 2u);
                                ++copied;
                            }
                            *cursor = 0;
                        }
                        written += ByteLength(scratch);
                    }
                }
            } else {
                if (unit == 0x000au) {
                    *AtUnit(out, written) = 0x000du;
                    ++written;
                }
                const unsigned short* const current = fields->buffer;
                *AtUnit(out, written) =
                    *AtUnit(const_cast<unsigned short*>(current), index);
                ++written;
            }
            buffer = fields->buffer;
            ++index;
            unit = *AtUnit(const_cast<unsigned short*>(buffer), index);
            if (unit == 0) {
                break;
            }
        }
    }
    *AtUnit(out, written) = 0;
}

void FEWideString::ExpandTagsInto(FEWideString* destination) {
    NativeWord word = reinterpret_cast<unsigned>(destination);
    ExpandTagsIntoBorrowed(&word);
}

void FEWideString::ExpandTagsIntoBorrowed(const volatile NativeWord* destinationCell) {
    auto* const fields = static_cast<volatile FEWideString*>(this);
    const unsigned short* const buffer = fields->buffer;
    const volatile unsigned short* cursor = buffer;
    unsigned unit = cursor[0];
    unsigned length = 0;
    if (unit != 0) {
        char scratch[0x100];
        const char* const firstName = Tags()->name;
        for (;;) {
            if ((unit & 0x8000u) != 0) {
                if (firstName != nullptr) {
                    const volatile EscapeTag* const entry = FindTag(unit);
                    if (entry != nullptr) {
                        const char* const tag = entry->name;
                        FormatTagged_5b30e0(unit & 0xffu, scratch, tag);
                        length += ByteLength(scratch);
                    }
                }
            } else {
                if (unit == 0x000au) {
                    ++length;
                }
                ++length;
            }
            ++cursor;
            unit = cursor[0];
            if (unit == 0) {
                break;
            }
        }
    }
    auto* const destination = reinterpret_cast<FEWideString*>(*destinationCell);
    auto* const target = static_cast<volatile FEWideString*>(destination);
    if (length + 1u > target->field_4) {
        destination->SetLength(length + 1u);
    }
    unsigned short* const out = target->buffer;
    ExpandTags(out);
}

void NFS_THISCALL FEWideString::ExpandTagsStorage(
    FEWideString* string, unsigned short* out) {
    string->ExpandTagsBorrowed(reinterpret_cast<const volatile NativeWord*>(&out));
}

void NFS_THISCALL FEWideString::ExpandTagsIntoStorage(
    FEWideString* string, FEWideString* destination) {
    string->ExpandTagsIntoBorrowed(reinterpret_cast<const volatile NativeWord*>(&destination));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b9230, nfs::frontend::FEWideString::ExpandTagsStorage);
NFS_DIAGNOSTIC_CODE(0x005b9230, nfs::frontend::FEWideString::ExpandTagsStorage);
NFS_BIND_CODE(0x005b9350, nfs::frontend::FEWideString::ExpandTagsIntoStorage);
NFS_DIAGNOSTIC_CODE(0x005b9350, nfs::frontend::FEWideString::ExpandTagsIntoStorage);
