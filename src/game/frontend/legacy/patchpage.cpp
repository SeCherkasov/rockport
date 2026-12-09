#include "game/text/game_language.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Opening EA's patch page for the region and language in the browser. Its
// one caller 0x0055BD10 is in frontend/lobbymessages.cpp; ShellExecuteA is
// also reached from frontend/registryimports.cpp.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00649F00, bare `ret`, no words: the region code in eax.
using Region6cbd20Fn = unsigned();
// 0x0056BB20, bare `ret`, no words: the current language in eax.
// ShellExecuteA through its import slot 0x008902E4: owner, operation, file,
// parameters, directory, show command; stdcall, six words.
using ShellExecute6cbd20Fn = int NFS_STDCALL(void* owner,
                                             const char* operation,
                                             const char* file,
                                             const char* parameters,
                                             const char* directory,
                                             int show);

const char* Text6cbd20(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x006CBD20, 160 bytes. Picks the patch page by region (0x00649F00, a
// table of 13 at 0x006CBDC0) and, for region 5, by language (0x0056BB20, a
// table of 8 at 0x006CBDF4), and opens it with ShellExecuteA(0, "open",
// page, 0, 0, 1). The answer is ShellExecuteA's; the caller tests it
// against 0x20.
//
// Region 1, 10 and above 12, and languages 1..4, land at 0x006CBDA5, which
// takes the page from the word the prologue's `push ecx` reserved and
// nothing ever wrote: whatever ecx held on entry. That is why ecx is taken
// here as the one register argument -- NFS_THISCALL with no stack words is
// the same contract (ecx in, bare `ret`, no words to clean) and passes it
// through unchanged.
int NFS_THISCALL OpenPatchPage_6cbd20(const char* entry_ecx) {
    const char* page = entry_ecx;
    switch (::nfs::CodeAt<Region6cbd20Fn>(0x00649f00u)()) {
    case 0x0:
        page = Text6cbd20(NFS_AT(rdata_008AF950));  // EN-US
        break;
    case 0x2:
        page = Text6cbd20(NFS_AT(rdata_008AF91C));  // KO
        break;
    case 0x3:
        page = Text6cbd20(NFS_AT(rdata_008AF8E8));  // JP
        break;
    case 0x4:
        page = Text6cbd20(NFS_AT(rdata_008AF8B4));  // TW
        break;
    case 0x5:
        switch (::nfs::text::GameLanguage::Current()) {
        case 0x0:
            page = Text6cbd20(NFS_AT(rdata_008AF744));  // EN-UK
            break;
        case 0x5:
            page = Text6cbd20(NFS_AT(rdata_008AF710));  // NL
            break;
        case 0x6:
            page = Text6cbd20(NFS_AT(rdata_008AF6DC));  // SV
            break;
        case 0x7:
            page = Text6cbd20(NFS_AT(rdata_008AF6A8));  // DA
            break;
        default:
            break;
        }
        break;
    case 0x6:
        page = Text6cbd20(NFS_AT(rdata_008AF818));  // FR
        break;
    case 0x7:
        page = Text6cbd20(NFS_AT(rdata_008AF7E4));  // DE
        break;
    case 0x8:
        page = Text6cbd20(NFS_AT(rdata_008AF7B0));  // IT
        break;
    case 0x9:
        page = Text6cbd20(NFS_AT(rdata_008AF77C));  // ES
        break;
    case 0xb:
        page = Text6cbd20(NFS_AT(rdata_008AF84C));  // ZH
        break;
    case 0xc:
        page = Text6cbd20(NFS_AT(rdata_008AF880));  // TH
        break;
    default:
        break;
    }
    return Global<ShellExecute6cbd20Fn*>(NFS_IMPORT_AT(ShellExecuteA))(
        nullptr, Text6cbd20(NFS_AT(rdata_008AF6A0)), page, nullptr, nullptr, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006cbd20, nfs::frontend::OpenPatchPage_6cbd20);
NFS_DIAGNOSTIC_CODE(0x006cbd20, nfs::frontend::OpenPatchPage_6cbd20);
