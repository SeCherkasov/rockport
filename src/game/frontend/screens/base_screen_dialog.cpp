#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/screens/base_screen.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* BaseScreen::ShowJoinDialog(int result) {
    auto* const fields = static_cast<volatile BaseScreen*>(this);
    if (result >= 0) {
        const char* const package = fields->packageName;
        using Animating = void*(const char*, const char*, unsigned, unsigned, unsigned);
        void* const dialog = CodeAt<Animating>(0x005985c0u)(
            package, reinterpret_cast<const char*>(NFS_AT(animatingFlagName)),
            0, 0x984b3ecbu,
            NFS_AT(bss_0091C39C, offsetof(copy::Bss_0091C39C, name_prefix)));
        *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091D26C)) = dialog;
        return dialog;
    }
    using Search = const char* NFS_REGPARM3(unsigned, unsigned);
    const char* text = CodeAt<Search>(0x0056bb80u)(0, 0x331f4f58u);
    if (text == nullptr) {
        text = CodeAt<Search>(0x0056bb80u)(0, 0x9bb9ccc3u);
    }
    const char* const package = fields->packageName;
    using OneButton = void*(const char*, const char*, unsigned, unsigned,
                            unsigned, unsigned, const char*);
    return CodeAt<OneButton>(0x00598970u)(
        package, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        1, 0x417b2601u, 0xffffffffu, 0xffffffffu, text);
}
}  // namespace nfs::frontend
