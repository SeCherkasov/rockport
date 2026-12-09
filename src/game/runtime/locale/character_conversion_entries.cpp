#include "game/runtime/locale/character_conversion.h"
#include "core/hook.h"

namespace nfs::runtime {
// Each cdecl front exposes S+4 without copying or normalizing incoming cells.
#define BORROW_CONVERSION(name, arguments, body) \
    __attribute__((naked, noipa)) int CharacterConversion::name arguments { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
                     :: "i"(&CharacterConversion::body) : "memory"); \
    }
BORROW_CONVERSION(ToWide, (unsigned short*, const char*, unsigned), WideIncoming)
BORROW_CONVERSION(ToNarrow, (char*, unsigned short), NarrowIncoming)
BORROW_CONVERSION(ToWideWithLocale, (void*, unsigned short*, const char*, unsigned), WideLocaleIncoming)
BORROW_CONVERSION(ToNarrowWithLocale, (void*, char*, unsigned short), NarrowLocaleIncoming)
#undef BORROW_CONVERSION
} // namespace nfs::runtime

NFS_BIND_CODE(0x00860930, nfs::runtime::CharacterConversion::ToWide);
NFS_DIAGNOSTIC_CODE(0x00860930, nfs::runtime::CharacterConversion::ToWide);
NFS_BIND_CODE(0x00860970, nfs::runtime::CharacterConversion::ToWideWithLocale);
NFS_DIAGNOSTIC_CODE(0x00860970, nfs::runtime::CharacterConversion::ToWideWithLocale);
NFS_BIND_CODE(0x007df050, nfs::runtime::CharacterConversion::ToNarrow);
NFS_DIAGNOSTIC_CODE(0x007df050, nfs::runtime::CharacterConversion::ToNarrow);
NFS_BIND_CODE(0x007df090, nfs::runtime::CharacterConversion::ToNarrowWithLocale);
NFS_DIAGNOSTIC_CODE(0x007df090, nfs::runtime::CharacterConversion::ToNarrowWithLocale);
