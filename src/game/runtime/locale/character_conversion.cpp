#include "game/runtime/diagnostics/diagnostic_report.h"
#include "platform/imports.h"
#include "game/runtime/locale/character_conversion.h"
#include "game/runtime/locale/state.h"
#include "game/runtime/thread_errors.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include <cstddef>

namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) ConversionLocale {
    unsigned references;
    unsigned codePage;
    unsigned char unk_08[0x0c];
    unsigned mappingLocale;
    unsigned char unk_18[0x10];
    int maximumCharacterBytes;
    unsigned char unk_2c[0x1c];
    const unsigned short* classes;
};
static_assert(offsetof(ConversionLocale, codePage) == 4);
static_assert(offsetof(ConversionLocale, mappingLocale) == 0x14);
static_assert(offsetof(ConversionLocale, maximumCharacterBytes) == 0x28);
static_assert(offsetof(ConversionLocale, classes) == 0x48);

const volatile ConversionLocale& Locale(volatile unsigned* words) {
    return *reinterpret_cast<const volatile ConversionLocale*>(words[0]);
}
char* NarrowDestination(volatile unsigned* words) {
    return reinterpret_cast<char*>(words[1]);
}
unsigned short* WideDestination(volatile unsigned* words) {
    return reinterpret_cast<unsigned short*>(words[1]);
}
const char* Source(volatile unsigned* words) {
    return reinterpret_cast<const char*>(words[2]);
}
void* CurrentLocale() {
    auto* locale = LocaleState::ThreadSnapshot().locale;
    auto* const shared = LocaleState::Published();
    if (locale != shared) locale = LocaleState::Refresh();
    return locale;
}
int InvalidSequence() {
    ThreadErrors::Number() = 0x2a;
    return -1;
}
using Decode = int NFS_STDCALL(unsigned, unsigned, const char*, int,
                                unsigned short*, int);
using Encode = int NFS_STDCALL(unsigned, unsigned, const unsigned short*, int,
                                char*, int, const char*, int*);
Decode* Decoder() { return *reinterpret_cast<Decode* volatile*>(static_cast<int>(NFS_IMPORT_AT(MultiByteToWideChar))); }
Encode* Encoder() { return *reinterpret_cast<Encode* volatile*>(static_cast<int>(NFS_IMPORT_AT(WideCharToMultiByte))); }
}

int CharacterConversion::WideIncoming(volatile unsigned* words) {
    void* const locale = CurrentLocale();
    // Refresh may call back: consume the original formals only afterwards.
    return ToWideWithLocale(locale, reinterpret_cast<unsigned short*>(words[0]),
                            reinterpret_cast<const char*>(words[1]), words[2]);
}
int CharacterConversion::NarrowIncoming(volatile unsigned* words) {
    void* const locale = CurrentLocale();
    return ToNarrowWithLocale(locale, reinterpret_cast<char*>(words[0]),
                              static_cast<unsigned short>(words[1]));
}

int CharacterConversion::NarrowLocaleIncoming(volatile unsigned* words) {
    if (words[1] == 0) return 0;
    if (Locale(words).mappingLocale == 0) {
        if (static_cast<unsigned short>(words[2]) > 0xffu) return InvalidSequence();
        *NarrowDestination(words) = static_cast<char>(words[2]);
        return 1;
    }
    int usedDefault = 0;
    // Native 7DF0F1 publishes the address of the original third formal.
    const int written = Encoder()(Locale(words).codePage, 0,
        reinterpret_cast<const unsigned short*>(const_cast<unsigned*>(&words[2])),
        1, NarrowDestination(words), Locale(words).maximumCharacterBytes,
        nullptr, &usedDefault);
    return written == 0 || usedDefault != 0 ? InvalidSequence() : written;
}

int CharacterConversion::WideLocaleIncoming(volatile unsigned* words) {
    if (Locale(words).maximumCharacterBytes != 1 &&
        Locale(words).maximumCharacterBytes != 2) {
        if (::nfs::runtime::DiagnosticReport::Report(2, reinterpret_cast<const char*>(NFS_AT(rdata_008C80F0)),
                0x46, nullptr, reinterpret_cast<const char*>(NFS_AT(rdata_008C80FC))) == 1) {
            asm volatile("int3" : : : "memory");
        }
    }
    if (words[2] == 0 || words[3] == 0) return 0;
    if (*Source(words) == 0) {
        if (words[1] != 0) *WideDestination(words) = 0;
        return 0;
    }
    if (Locale(words).mappingLocale == 0) {
        if (words[1] != 0) *WideDestination(words) = static_cast<unsigned char>(*Source(words));
        return 1;
    }
    const unsigned lead = static_cast<unsigned char>(*Source(words));
    if ((Locale(words).classes[lead] & 0x8000u) != 0) {
        if (Locale(words).maximumCharacterBytes > 1 &&
            static_cast<int>(words[3]) >= Locale(words).maximumCharacterBytes) {
            if (Decoder()(Locale(words).codePage, 9, Source(words),
                    Locale(words).maximumCharacterBytes, WideDestination(words), words[1] != 0) != 0) {
                // The system conversion may have modified aliased locale data.
                return Locale(words).maximumCharacterBytes;
            }
        }
        if (words[3] >= static_cast<unsigned>(Locale(words).maximumCharacterBytes) &&
            Source(words)[1] != 0) return Locale(words).maximumCharacterBytes;
        return InvalidSequence();
    }
    if (Decoder()(Locale(words).codePage, 9, Source(words), 1,
            WideDestination(words), words[1] != 0) == 0) return InvalidSequence();
    return 1;
}
} // namespace nfs::runtime
