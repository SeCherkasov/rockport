#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/keyboard_keypad_presentation.h"
#include <bit>
#include "game/frontend/language/text_encoding.h"
#include "game/frontend/language/language_services.h"
#include "game/text/game_language.h"
#include "game/frontend/text/fewidestring.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SetTagged_515bb0(void*, unsigned);
}
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* Request() { return Global<void*>(NFS_AT(bss_0091CF90)); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
using Tag = void(void*, unsigned);
using Format = int(char*, unsigned, const char*, ...);
using Hash = unsigned(const char*);
using Widen = void(unsigned short*, const char*);
using Length = unsigned(const char*);
}

void KeyboardKeypadPresentation::ConfigureRequest() {
    Fields()->field_318 = static_cast<const char*>(Request()) + 0x32c;
    int allowed = At<int>(Request(), 0x324);
    if (allowed > 0x9c) allowed = 0x9c;
    Fields()->field_34 = allowed;
    Fields()->field_320 = At<unsigned>(Request(), 0x318);
    Fields()->field_324 = At<unsigned>(Request(), 0x31c);
    Fields()->field_328 = At<unsigned>(Request(), 0x328);
    Fields()->field_30 = 0;
}

void KeyboardKeypadPresentation::ConfigureLocale() {
    const unsigned mode = ::nfs::text::GameLanguage::Current();
    Fields()->field_2c = (mode - 1u) <= 5u ? mode : 0u;
}

void KeyboardKeypadPresentation::ResolveControls() {
    void* control = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Fields()->field_10), 0x5bc, FEObjectKind::Image);
    ::nfs::Named<Tag>(&::nfs::frontend::SetTagged_515bb0)(control, 0x5bc);
    control = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Fields()->field_10), 0x682, FEObjectKind::Image);
    ::nfs::Named<Tag>(&::nfs::frontend::SetTagged_515bb0)(control, 0x682);
    const unsigned kind = Fields()->field_328;
    Fields()->field_38 = 1;
    Fields()->field_39 = 0;
    Fields()->field_3a = 0;
    Fields()->field_3b = 0;
    if (kind == 3 || kind == 5) Fields()->field_3a = 1;
    Fields()->field_3c = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Fields()->field_10), 0xadda7e89, FEObjectKind::Text);
    Fields()->field_40 = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Fields()->field_10), 0xa2deef46);
    Fields()->field_44 = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Fields()->field_10), 0x128fdcb8, FEObjectKind::Image);
    Fields()->field_330 = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Fields()->field_10), 0x95d7d3d2);
}

void* KeyboardKeypadPresentation::FindFormattedKey(char* name, unsigned format, unsigned key) {
    ::nfs::CodeAt<Format>(0x00515e20)(name, 0x20, Text(format), key);
    const unsigned hash = ::nfs::Named<Hash>(&::nfs::str::HashUpperUnsigned)(name);
    // The package is read after both formatter and hash callbacks.
    void* const package = Fields()->field_10;
    return FEPackage::FindCurrentObjectByHash(static_cast<const char*>(package), hash);
}

void KeyboardKeypadPresentation::BuildKeyWidgets(Workspace& workspace) {
    for (unsigned slot = 0; slot != 0x2d; ++slot) {
        const unsigned key = slot + 1;
        Fields()->field_48[slot] = FindFormattedKey(workspace.name, NFS_AT(rdata_008A16C4), key);
        Fields()->field_fc[slot] = FindFormattedKey(workspace.name, NFS_AT(rdata_008A16B0), key);
        Fields()->field_1b0[slot] = FindFormattedKey(workspace.name, NFS_AT(rdata_008A16A4), key);
        Fields()->field_264[slot] = FindFormattedKey(workspace.name, NFS_AT(rdata_008A1690), key);
    }
}

void KeyboardKeypadPresentation::ApplyLayout() {
    if (Fields()->field_328 != 0 || ::nfs::text::GameLanguage::Current() == 8) {
        void* control = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(Fields()->field_10), 0x2c99c4e2);
        FEObject::HideTree(reinterpret_cast<FEObject*>(control));
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(Fields()->field_10), 0xdcbc8286, 0x1ca7c0, 1);
    }
    if (Fields()->field_328 == 5) {
        // Native holds this package across both hash callbacks.
        void* const package = Fields()->field_10;
        const unsigned shown = ::nfs::Named<Hash>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(showFieldToken)));
        const unsigned disabled = ::nfs::Named<Hash>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A1680)));
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(static_cast<const char*>(package), disabled, shown, 1);
    }
    ::nfs::frontend::language::SetObjectTextKey(Fields()->field_10, 0x42adb44c, 0x7f042bcd);
}

void KeyboardKeypadPresentation::SetCaption(Workspace& workspace) {
    void* const converter = Global<void*>(NFS_AT(bss_0091CF84));
    void* const label = Fields()->field_3c;
    const char* const key = reinterpret_cast<const char*>(keyboard_) + 0x334;
    if (converter == nullptr)
        ::nfs::CodeAt<Widen>(0x004611c0)(workspace.caption, key);
    else
        ::nfs::frontend::language::TextEncoding::Widen(converter, workspace.caption, 0x800,
                                                     reinterpret_cast<const unsigned char*>(key));
    reinterpret_cast<FEWideString*>(static_cast<unsigned char*>(label) + 0x64)->AssignWide(workspace.caption);
    At<unsigned>(label, 0x1c) |= 0x400000;
}

unsigned KeyboardKeypadPresentation::PublishInputTarget() {
    const unsigned length = ::nfs::CodeAt<Length>(0x00460c50)(Fields()->field_318);
    Fields()->field_30 = std::bit_cast<int>(length);
    Global<void*>(NFS_AT(bss_0091CF34)) = keyboard_;
    Global<unsigned>(NFS_AT(bss_0091CF30)) = 1;
    return length;
}

unsigned KeyboardKeypadPresentation::Initialize() {
    Workspace workspace;
    ConfigureRequest();
    ConfigureLocale();
    ResolveControls();
    BuildKeyWidgets(workspace);
    ApplyLayout();
    SetCaption(workspace);
    return PublishInputTarget();
}
}  // namespace nfs::frontend
