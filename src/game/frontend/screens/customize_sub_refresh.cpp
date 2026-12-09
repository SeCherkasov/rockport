#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/text/game_language.h"
#include "game/frontend/garage/customize_screen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/customize_sub_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SetField24_515b90(void* object, unsigned value);
}

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    return place;
}



using PrintFn = int(char* buffer, unsigned room, const char* format, ...);


using AnnounceTextFn = int(void* node, unsigned key, const char* format, ...);



using PublishFn = void(void* node, unsigned value);

using AskFn = int NFS_THISCALL(void* self, void* subject);

constexpr unsigned kChild = 0xd0582febu;
constexpr unsigned kLast = 0x8805e665u;

void FoldToLower(char* text) {
    char* place = text;
    for (;;) {
        signed char value = static_cast<signed char>(*place);
        if (value >= 0x41 && value <= 0x5a) {
            value = static_cast<signed char>(value | 0x20);
        }
        *place = static_cast<char>(value);
        if (place[1] == '\0') {
            return;
        }
        ++place;
    }
}

}

void CustomizeSubScreen::Refresh() {
    void* const self = this;
    auto* const inherited = static_cast<volatile IconScrollerMenu*>(&menu);
    reinterpret_cast<CustomizeScreen*>(self)->Refresh();

    char caption[0x40];
    const char* const found =
        ::nfs::frontend::language::LookupText(captionHash);
    ::nfs::CodeAt<PrintFn>(0x004647e0u)(caption, 0x40u, Text(NFS_AT(singleStringFormat)),
                                        found);

    const int mode = __builtin_bit_cast(int, ::nfs::text::GameLanguage::Current());
    if (mode != 2 && mode != 0xd && caption[0] != '\0') {
        FoldToLower(caption);
    }

    ::nfs::frontend::FormatPackageText(
        const_cast<char*>(inherited->base.packageName), 0xb71b576du, Text(NFS_AT(singleStringFormat)), caption);

    PublishFn* const publish = ::nfs::Named<PublishFn>(&::nfs::frontend::SetField24_515b90);

    const int page = categorySigned;
    bool announced = false;
    if (page == 0x103 || page == 0x302) {
        void* const subject = inherited->scroller.panel.selected;
        int answer = 0;
        if (subject != nullptr) {
            void* const seat = &menu.scroller.panel;
            void* const* const table = *reinterpret_cast<void* const* const*>(
                seat);
            answer = reinterpret_cast<AskFn*>(table[9])(seat, subject);
        }
        if (answer == static_cast<int>(secondSelectionWord)) {
            FEObject::ShowTree(FEPackage::FindCurrentObjectByHash(inherited->base.packageName, kChild));
            publish(FEPackage::FindCurrentObjectByHash(inherited->base.packageName, kChild, FEObjectKind::Image),
                    0x1a777e25u);
            announced = true;
        } else if (answer == static_cast<int>(firstSelectionWord)) {
            FEObject::ShowTree(FEPackage::FindCurrentObjectByHash(inherited->base.packageName, kChild));
            publish(FEPackage::FindCurrentObjectByHash(inherited->base.packageName, kChild, FEObjectKind::Image),
                    0x696ae039u);
            announced = true;
        }
    }
    if (!announced) {
        FEObject::HideTree(FEPackage::FindCurrentObjectByHash(inherited->base.packageName, kChild));
    }

    const bool quiet = (At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) &
                        1u) == 0u &&
                       Global<unsigned char>(NFS_AT(bss_009B9E8D)) == 0u &&
                       categorySigned == 0x802;
    const char* const packageName = inherited->base.packageName;
    if (quiet) {
        FEObject::ShowTree(FEPackage::FindCurrentObjectByHash(packageName, kLast));
    } else {
        FEObject::HideTree(FEPackage::FindCurrentObjectByHash(packageName, kLast));
    }
}

}  // namespace nfs::frontend
