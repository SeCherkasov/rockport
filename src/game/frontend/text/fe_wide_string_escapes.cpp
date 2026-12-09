#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/text/fewidestring.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/text/fe_escape_tags.h"
#include "game/frontend/original_data/objects.h"
#include "game/video/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend::text_detail {

// Retail 0x008F57B0: escape names and the upper byte of the encoded unit.
// Keep the original string targets, including names shared with other readers.
EscapeTag escapeTags[14] = {
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2B40), 0xc100, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2B38), 0xc200, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2B30), 0xc300, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2B28), 0xc400, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2AF4 + 0x30), 0x8600, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2AF4 + 0x2c), 0x8700, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2AF4 + 0x28), 0x8800, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2AF4 + 0x24), 0x8900, 0},
    {reinterpret_cast<const char*>(copy::raw::lowercaseRToken), 0x8100, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2AF4 + 0x20), 0x8200, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2AF4 + 0x1c), 0x8300, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2AF4 + 0x18), 0x8400, 0},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A2AF4 + 0x14), 0x8500, 0},
    {nullptr, 0, 0},
};

}  // namespace nfs::frontend::text_detail

namespace nfs::frontend {
void WideCopy_5b37c0(unsigned short* destination, const unsigned short* source);

namespace {
typedef unsigned ArgumentWord __attribute__((may_alias));
using text_detail::EscapeTag;

const volatile EscapeTag* EscapeTable() {
    const volatile EscapeTag* entry = text_detail::escapeTags;
    // Preserve the existing table-address transport through the loop.
    __asm__("" : "+r"(entry));
    return entry;
}

unsigned NameLength(const char* name) {
    const char* walk = name;
    while (*walk != 0) {
        ++walk;
    }
    return static_cast<unsigned>(walk - name);
}

template <class Ch>
bool NameMatchesHere(const char* name, const volatile Ch* text) {
    unsigned step = 0;
    while (name[step] != 0) {
        const Ch actual = text[step];
        if (actual == 0) {
            // An exhausted source also matches a prefix of the escape name.
            return true;
        }
        if (static_cast<Ch>(static_cast<signed char>(name[step])) != actual) {
            return false;
        }
        ++step;
    }
    return true;
}

template <class Ch>
void AssignEscapedText(FEWideString* text, const volatile Ch* source,
                       volatile ArgumentWord* sourceCell) {
    auto* const fields = static_cast<volatile FEWideString*>(text);
    if (source == nullptr) {
        if constexpr (sizeof(Ch) == 2) {
            const unsigned capacity = fields->field_4;
            *sourceCell = 0;
            if (capacity < 1u) {
                text->SetLength(1u);
            }
        } else {
            *sourceCell = 0;
            if (fields->field_4 < 1u) {
                text->SetLength(1u);
            }
        }
        unsigned short* const destination = fields->buffer;
        WideCopy_5b37c0(destination, reinterpret_cast<const unsigned short*>(
            const_cast<const ArgumentWord*>(sourceCell)));
        return;
    }

    // Count before reserving; the source may overlap the held buffer.
    unsigned units = 0;
    if (source[0] != 0) {
        unsigned index = 0;
        do {
            const Ch here = source[index];
            ++index;
            if (here != 0x0d) {
                ++units;
            }
            if (here != 0x5c) {
                continue;
            }

            signed char letter = static_cast<signed char>(
                static_cast<unsigned char>(
                    static_cast<unsigned>(source[index]) & 0xffu));
            if (letter >= 0x41 && letter <= 0x5a) {
                letter = static_cast<signed char>(letter + 0x20);
            }
            if (letter == 0) {
                break;
            }

            const volatile EscapeTag* entry = EscapeTable();
            const char* name = entry->name;
            *sourceCell = reinterpret_cast<unsigned>(entry);
            while (name != nullptr) {
                if (NameMatchesHere(name, source + index)) {
                    unsigned after = index + NameLength(name);
                    while (source[after] != 0) {
                        if (source[after] == 0x5c) {
                            index = after + 1;
                            break;
                        }
                        if (source[after] < 0x30 || source[after] > 0x39) {
                            break;
                        }
                        ++after;
                    }
                    if (source[after] == 0x5c) {
                        break;
                    }
                }
                const unsigned next = *sourceCell + sizeof(EscapeTag);
                *sourceCell = next;
                entry = reinterpret_cast<const volatile EscapeTag*>(next);
                name = entry->name;
            }
        } while (source[index] != 0);
    }

    if (units + 1u > fields->field_4) {
        text->SetLength(units + 1u);
    }

    unsigned out = 0;
    if (source[0] != 0) {
        unsigned index = 0;
        do {
            const Ch here = source[index];
            ++index;
            const unsigned opened = index;

            if (here == 0x5c) {
                // A failed table entry leaves its digits for the next entry.
                unsigned number = 0;

                const volatile EscapeTag* entry = EscapeTable();
                const char* const firstName = entry->name;
                auto* const expanded = reinterpret_cast<volatile unsigned char*>(sourceCell);
                *expanded = 0;
                const char* nextName = firstName;
                while (nextName != nullptr) {
                    const char* const name = entry->name;
                    if (name != nullptr && NameMatchesHere(name, source + opened)) {
                        unsigned after = opened + NameLength(name);
                        while (source[after] != 0) {
                            if (source[after] == 0x5c) {
                                index = after + 1;
                                *expanded = 1;
                                const unsigned short unit =
                                    static_cast<unsigned short>(
                                        (number & 0xffu) | entry->code);
                                unsigned short* const destination =
                                    fields->buffer;
                                destination[out] = unit;
                                ++out;
                                break;
                            }
                            if (source[after] < 0x30 || source[after] > 0x39) {
                                break;
                            }
                            number = number * 10u +
                                     static_cast<unsigned>(source[after]) - 0x30u;
                            ++after;
                        }
                        if (source[after] == 0x5c) {
                            break;
                        }
                    }
                    ++entry;
                    nextName = entry->name;
                }

                if (firstName == nullptr || *expanded == 0) {
                    const unsigned short unit =
                        static_cast<unsigned short>(source[index - 1]);
                    unsigned short* const destination = fields->buffer;
                    destination[out] = unit;
                    ++out;
                }
            } else if (here != 0x0d) {
                unsigned short* const destination = fields->buffer;
                destination[out] = static_cast<unsigned short>(here);
                ++out;
            }
        } while (source[index] != 0);
    }

    unsigned short* const destination = fields->buffer;
    destination[out] = 0;
}

}  // namespace

void FEWideString::AssignEscaped(const signed char* source) {
    NativeWord word = reinterpret_cast<unsigned>(source);
    AssignEscapedSignedBorrowed(&word);
}

void FEWideString::AssignEscaped(const unsigned char* source) {
    NativeWord word = reinterpret_cast<unsigned>(source);
    AssignEscapedBytesBorrowed(&word);
}

void FEWideString::AssignEscaped(const unsigned short* source) {
    NativeWord word = reinterpret_cast<unsigned>(source);
    AssignEscapedWideBorrowed(&word);
}

void FEWideString::AssignEscapedSignedBorrowed(volatile NativeWord* sourceCell) {
    const auto* const source = reinterpret_cast<const signed char*>(*sourceCell);
    AssignEscapedText(this, source, sourceCell);
}

void FEWideString::AssignEscapedBytesBorrowed(volatile NativeWord* sourceCell) {
    const auto* const source = reinterpret_cast<const unsigned char*>(*sourceCell);
    AssignEscapedText(this, source, sourceCell);
}

void FEWideString::AssignEscapedWideBorrowed(volatile NativeWord* sourceCell) {
    const auto* const source = reinterpret_cast<const unsigned short*>(*sourceCell);
    AssignEscapedText(this, source, sourceCell);
}

void NFS_THISCALL FEWideString::AssignEscapedSignedStorage(
    FEWideString* string, const signed char* source) {
    string->AssignEscapedSignedBorrowed(reinterpret_cast<volatile NativeWord*>(&source));
}

void NFS_THISCALL FEWideString::AssignEscapedBytesStorage(
    FEWideString* string, const unsigned char* source) {
    string->AssignEscapedBytesBorrowed(reinterpret_cast<volatile NativeWord*>(&source));
}

void NFS_THISCALL FEWideString::AssignEscapedWideStorage(
    FEWideString* string, const unsigned short* source) {
    string->AssignEscapedWideBorrowed(reinterpret_cast<volatile NativeWord*>(&source));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bcef0, nfs::frontend::FEWideString::AssignEscapedSignedStorage);
NFS_DIAGNOSTIC_CODE(0x005bcef0, nfs::frontend::FEWideString::AssignEscapedSignedStorage);
NFS_BIND_CODE(0x005bd190, nfs::frontend::FEWideString::AssignEscapedBytesStorage);
NFS_DIAGNOSTIC_CODE(0x005bd190, nfs::frontend::FEWideString::AssignEscapedBytesStorage);
NFS_BIND_CODE(0x005bd430, nfs::frontend::FEWideString::AssignEscapedWideStorage);
NFS_DIAGNOSTIC_CODE(0x005bd430, nfs::frontend::FEWideString::AssignEscapedWideStorage);
