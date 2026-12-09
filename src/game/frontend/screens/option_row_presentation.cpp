#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/screens/option_row_presentation.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char* format, ...); }
namespace nfs::frontend {
int Printf_5252d0(void* package, unsigned key, const char* format, ...);
void* NFS_THISCALL LookupField20(void* table, void* name);
void* NFS_THISCALL FindByName_5b5b70(void* owner, const char* name);
void* NFS_THISCALL FindByName_5b7580(void* owner, const char* name);
void* NFS_THISCALL FindByMatcher(void* owner, const void* key);

namespace {
constexpr unsigned kStatusOff = 0x0016a259u;
constexpr unsigned kFixedLeaderboardKeys[] = {
    0x502caa6du, 0x68be9ca9u, 0xe7adc641u,
    0xe7ae52a2u, 0xe7aedf03u, 0xe7af6b64u
};

struct StatusRequest {
    const char* package;
    unsigned key;
};

#define ROW_FRAME __attribute__((noipa, optimize("no-omit-frame-pointer")))
#define ROW_CLOBBERS "ecx", "edx", "cc", "memory", \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

// The empty-text/format pair survives the first hash. The four Printf words
// then survive the second hash, whose package was captured after Printf.
ROW_FRAME StatusRequest ClearNameAndCaptureStatus(OptionRowPresentation* rows,
                                                 unsigned row) {
    volatile unsigned frame = 0;
    const char* package = static_cast<volatile OptionRowPresentation*>(rows)->packageName;
    unsigned key;
    asm volatile(
        "pushl %[empty]\n\tpushl %[textFormat]\n\tpushl %%edi\n\t"
        "pushl %[nameFormat]\n\tcall %P[hash]\n\taddl $8, %%esp\n\t"
        "pushl %%eax\n\tpushl %%esi\n\tcall %P[print]\n\t"
        "movl 0x10(%%ebx), %%esi\n\tpushl %%edi\n\tpushl %[statusFormat]\n\t"
        "call %P[hash]\n\taddl $24, %%esp"
        : "=a"(key), "+S"(package)
        : "b"(rows), "D"(row), [empty] "i"(&::nfs::copy::raw::sharedZeroSentinel[0]),
          [textFormat] "i"(&::nfs::copy::raw::singleStringFormat[0]),
          [nameFormat] "i"(&::nfs::copy::raw::rdata_0089DBD8[0]),
          [statusFormat] "i"(&::nfs::copy::raw::rdata_0089DD60[0]),
          [hash] "i"(&::nfs::str::HashFormatted),
          [print] "i"(&Printf_5252d0), [frame] "m"(frame)
        : ROW_CLOBBERS);
    return {package, key};
}

ROW_FRAME void BlankFormattedField(const char* heldPackage, unsigned row,
                                   const char* pattern) {
    volatile unsigned frame = 0;
    asm volatile(
        "pushl %[space]\n\tpushl %%edi\n\tpushl %%ebx\n\t"
        "call %P[hash]\n\taddl $8, %%esp\n\tpushl %%eax\n\t"
        "pushl %%esi\n\tcall %P[print]\n\taddl $12, %%esp"
        : : "S"(heldPackage), "D"(row), "b"(pattern),
            [space] "i"(&::nfs::copy::raw::rdata_0089DFA0[0]),
            [hash] "i"(&::nfs::str::HashFormatted),
            [print] "i"(&Printf_5252d0), [frame] "m"(frame)
        : "eax", ROW_CLOBBERS);
}

// The six trailing three-word Printf packets are retired together, as in
// 541BB7..541C1B. Each call takes a fresh package from the shared prefix.
ROW_FRAME void BlankFixedLeaderboardFields(OptionRowPresentation* rows) {
    volatile unsigned frame = 0;
    const unsigned* key = kFixedLeaderboardKeys;
    unsigned remaining = 6;
    asm volatile(
        "1:\n\tmovl 0x10(%%esi), %%edx\n\tpushl %[space]\n\t"
        "pushl (%%edi)\n\tpushl %%edx\n\tcall %P[print]\n\t"
        "addl $4, %%edi\n\tdecl %%ebx\n\tjnz 1b\n\taddl $72, %%esp"
        : "+D"(key), "+b"(remaining)
        : "S"(rows), [space] "i"(&::nfs::copy::raw::rdata_0089DFA0[0]),
          [print] "i"(&Printf_5252d0), [frame] "m"(frame)
        : "eax", ROW_CLOBBERS);
}

ROW_FRAME void* FindInPackageTable(const char* heldPackage) {
    volatile unsigned frame = 0;
    void* found;
    asm volatile(
        "pushl %%esi\n\tcall %P[current]\n\tmovl %%eax, %%ecx\n\t"
        "call %P[find]"
        : "=a"(found)
        : "S"(heldPackage), [current] "i"(&FEPackageManager::Current),
          [find] "i"(&LookupField20), [frame] "m"(frame)
        : ROW_CLOBBERS);
    return found;
}
#undef ROW_CLOBBERS
#undef ROW_FRAME
}  // namespace

void OptionRowPresentation::ResetStatus(const char* heldPackage, unsigned statusKey) {
    if (heldPackage == nullptr)
        return;
    void* const engine = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    // Native captures the engine before scanning the held package text.
    unsigned length = 0;
    const volatile char* cursor = heldPackage;
    while (*cursor++ != '\0')
        ++length;
    if (length == 0)
        return;

    void* owner;
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_0091D218)) > 0) {
        owner = FindInPackageTable(heldPackage);
    } else {
        void* const root = *static_cast<void* volatile*>(engine);
        owner = FindByName_5b5b70(static_cast<unsigned char*>(root) + 0xd8, heldPackage);
        if (owner == nullptr) {
            void* const freshRoot = *static_cast<void* volatile*>(engine);
            owner = FindByName_5b7580(freshRoot, heldPackage);
        }
    }
    if (owner == nullptr)
        return;
    void* const status = FindByMatcher(owner, reinterpret_cast<const void*>(statusKey));
    if (status == nullptr)
        return;
    void* const off = static_cast<::nfs::frontend::FEObject*>(status)->FindScript(reinterpret_cast<const void*>(kStatusOff));
    if (off == nullptr)
        return;
    static_cast<::nfs::frontend::FEObject*>(status)->MakeScriptCurrent(off, 0);
    *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(off) + 0x10) = 0;
}

void OptionRowPresentation::ClearNamesAndResetStatus() {
    for (unsigned row = 1; row < 8; ++row) {
        const StatusRequest status = ClearNameAndCaptureStatus(this, row);
        ResetStatus(status.package, status.key);
    }
}

void OptionRowPresentation::BlankLeaderboardRows(int first, int last) {
    if (first < 1 || last > 10 || first > last)
        return;
    // These are RANK, GAMERTAG, COLUMN3, COLUMN4, COLUMN5, COLUMN6, in order.
    const char* const patterns[] = {
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E0B0)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E0A4)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E098)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E378)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E36C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E360))
    };
    for (int row = first; row <= last; ++row) {
        for (const char* pattern : patterns) {
            const char* const package = static_cast<volatile OptionRowPresentation*>(this)->packageName;
            BlankFormattedField(package, static_cast<unsigned>(row), pattern);
        }
    }
    BlankFixedLeaderboardFields(this);
}

void NFS_THISCALL ClearOptionRowPresentation(OptionRowPresentation* rows) {
    rows->ClearNamesAndResetStatus();
}
void NFS_THISCALL BlankLeaderboardRowPresentation(OptionRowPresentation* rows,
                                                  int first, int last) {
    rows->BlankLeaderboardRows(first, last);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053e400, nfs::frontend::ClearOptionRowPresentation);
NFS_DIAGNOSTIC_CODE(0x0053e400, nfs::frontend::ClearOptionRowPresentation);
NFS_BIND_CODE(0x00541ab0, nfs::frontend::BlankLeaderboardRowPresentation);
NFS_DIAGNOSTIC_CODE(0x00541ab0, nfs::frontend::BlankLeaderboardRowPresentation);
