#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/option_rows.h"

#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL LinkThenSettle_5922b0(void*, void*);

void OptionRows::BuildTextRows() {
    SelectAndClear(0xc52b0819u);
    SelectAndClear(0x6e266928u);
    SelectAndClear(0xabf6f060u);
    SelectAndClear(0x6a0831f6u);

    if (*reinterpret_cast<volatile unsigned char*>(NFS_AT(lobbySharedLimits)) > 0) {
        int number = 0;
        do {
            OptionRow* row = OptionRow::Allocate();
            ++number;
            void* text = FindNumberedWidget(
                reinterpret_cast<const char*>(NFS_AT(rdata_0089DD30)), number, 0x24);
            if (text != nullptr && static_cast<volatile OptionWidget*>(text)->kind != 2) text = nullptr;
            // 00537c11: this caller writes next before previous on the new cell.
            OptionRow::AppendWidget(row, text, false);
            LinkThenSettle_5922b0(reinterpret_cast<unsigned char*>(screen_) + 0x30, row);
        } while (number < *reinterpret_cast<volatile unsigned char*>(NFS_AT(lobbySharedLimits)));
    }
    PublishTextFooter();
}

void OptionRows::PublishTextFooter() {
    using Publish = int(const char*, unsigned, const char*, ...);
    auto* profile = *reinterpret_cast<unsigned char* volatile*>(NFS_AT(bss_0091CF90));
    unsigned key = *reinterpret_cast<volatile unsigned*>(profile + 0x13c) != 0 ? 0x459ea230u : 0xfece4e04u;
    const char* screen = PackageName();
    ::nfs::frontend::FormatPackageText(screen, 0xda0a16ccu, ::nfs::frontend::language::LookupText(key));
}

void NFS_THISCALL BuildScrollTextRows_5379d0(void* self) {
    OptionRows(self).BuildTextRows();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005379d0, nfs::frontend::BuildScrollTextRows_5379d0);
NFS_DIAGNOSTIC_CODE(0x005379d0, nfs::frontend::BuildScrollTextRows_5379d0);
