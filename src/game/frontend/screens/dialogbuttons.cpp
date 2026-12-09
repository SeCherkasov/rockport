#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/festring.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void SetFlagById_515f20(void* key, unsigned id, unsigned char enable);
}  // namespace nfs::frontend
namespace nfs::str {
int Format(char* destination, const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// 0x0078D6D0 -- the buttons of a dialog box. Three named pairs
// ("Button%d" and "Button%d_Text") are taken off the screen first, and then
// as many of them as the caller asked for are put back with their captions
// and their highlight state.
//
// The object comes in ecx; three words come on the stack (`ret 0xc` at
// 0x0078D872): how many buttons, the array of captions, and which of them
// starts out chosen. A negative choice means the last button, and the original
// writes that back over its own argument slot.
//
// Only one and two buttons are built. Any other count leaves the screen with
// all three pairs detached, which is what the original does by falling
// straight to its epilogue at 0x0078D9B0.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// These remaining helpers live at addresses we have replaced
// ourselves, so the calls are written `CodeAt` and not `OriginalAt`: what the
// original reaches by that address is whatever stands there now, and by the
// time the module is installed that is our own body. `OriginalAt` on such an
// address would come straight back here.
//
// All of them are cdecl -- each one opens on `mov r,[esp+0x4]` and ends on a
// bare `ret` -- so the argument counts below are the widest frame slot each
// body reads, and nothing takes its arguments off the stack itself.

// 0x00524850 and 0x005251E0: the widget of a hashed name, the second of the
// two accepting only the kind that carries text.
// 0x00514C70 and 0x00514CC0: the widget taken off the screen and put back.
// 0x00515F20 and 0x00515E90: the screen told about one of its names.
//
// The state is a BYTE and not a word: 0x00515F20 asks it as
// `cmp BYTE PTR [esp+0x10],0x1` at 0x00515F64, and one is the only value it
// tells apart -- one clears the bit, anything else sets it. Our body at that
// address takes `unsigned char` for the same reason.
using MarkFn = void(void* screen, unsigned name, unsigned char state);
using PickFn = void(void* screen, unsigned name);
// 0x00524920: a value bound to a name. The trailing flag is a BYTE as well --
// `mov al,BYTE PTR [esp+0x18]` at 0x00524968 -- and it only decides whether
// the child's +0x10 is cleared a second time.
using HashFn = unsigned(const char* text);
// 0x004647C0 is bSPrintf, and it answers with the character count: it forwards
// to bVSPrintf at 0x004643D0 and returns without touching eax afterwards. The
// answer is dropped at every call here, but the type has to say it, because
// that is what the body at that address returns.
using PrintFn = int(char* out, const char* format, ...);

// The two names every button answers to.
constexpr auto kFaceFormat = NFS_DATA_LOCATION(rdata_0089ECDC);  // "Button%d"
constexpr auto kTextFormat = NFS_DATA_LOCATION(rdata_008B6948);  // "Button%d_Text"

constexpr unsigned kChosen = 0x249db7b7u;
constexpr unsigned kPlain = 0x7ab5521au;

}  // namespace

void NFS_THISCALL SetUpDialogButtons_78d6d0(void* self, unsigned count,
                                            const void* const* captions,
                                            int chosen) {
    At<unsigned char>(self, 0x44) = static_cast<unsigned char>(count);
    if (chosen < 0) {
        // 0x0078D6E8: the original writes the last index back over its own
        // argument slot, and reads it from there again below.
        chosen = static_cast<int>(count) - 1;
    }

    char name[0x20];

    // 0x0078D700: all three pairs come off the screen first.
    for (unsigned button = 1u; button != 4u; ++button) {
        ::nfs::Named<PrintFn>(&::nfs::str::Format)(
            name, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kFaceFormat)), button);
        void* const face = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)),
            ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name));
        FEObject::HideTree(reinterpret_cast<FEObject*>(face));
        ::nfs::Named<MarkFn>(&::nfs::frontend::SetFlagById_515f20)(At<void*>(self, 0x10),
                                          At<unsigned>(face, 0x10), 0u);

        ::nfs::Named<PrintFn>(&::nfs::str::Format)(
            name, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kTextFormat)), button);
        FEObject::HideTree(
            FEPackage::FindCurrentObjectByHash(
                static_cast<const char*>(At<void*>(self, 0x10)),
                ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name)));
    }

    if (count == 1u) {
        // 0x0078D77C: one button, always the chosen one.
        At<unsigned>(self, 0x34) = 1u;
        ::nfs::Named<PrintFn>(&::nfs::str::Format)(
            name, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kFaceFormat)), 1u);
        const unsigned face = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name);
        At<unsigned>(self, 0x2c) = face;
        FEObject::ShowTree(
            FEPackage::FindCurrentObjectByHash(static_cast<const char*>(At<void*>(self, 0x10)), face));
        ::nfs::Named<MarkFn>(&::nfs::frontend::SetFlagById_515f20)(At<void*>(self, 0x10),
                                          At<unsigned>(self, 0x2c), 1u);
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(At<void*>(self, 0x10)), At<unsigned>(self, 0x2c), kChosen, 1u);

        ::nfs::Named<PrintFn>(&::nfs::str::Format)(
            name, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kTextFormat)), 1u);
        void* const label = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)),
            ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name), FEObjectKind::Text);
        void* const text = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)),
            ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name));
        static_cast<FEString*>(label)->SetConvertedText(
            static_cast<const char*>(captions[0]));
        FEObject::ShowTree(reinterpret_cast<FEObject*>(text));
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(At<void*>(self, 0x10)), ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name), kChosen, 1u);

        ::nfs::CodeAt<PickFn>(0x00515e90u)(At<void*>(self, 0x10),
                                          At<unsigned>(self, 0x2c));
        FEObject::HideTree(
            FEPackage::FindCurrentObjectByHash(static_cast<const char*>(At<void*>(self, 0x10)), 0x7c64b811u));
        return;
    }

    if (count != 2u) {
        return;
    }

    // 0x0078D87E: two buttons, and they are the second and the third of the
    // three -- the record for each is three words wide at +0x2C.
    for (int index = 0; index < 2; ++index) {
        const unsigned button = static_cast<unsigned>(index) + 2u;
        unsigned* const record =
            &At<unsigned>(self, 0x2c + static_cast<unsigned>(index) * 0xcu);
        record[2] = button - 1u;

        ::nfs::Named<PrintFn>(&::nfs::str::Format)(
            name, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kFaceFormat)), button);
        record[0] = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name);
        FEObject::ShowTree(
            FEPackage::FindCurrentObjectByHash(static_cast<const char*>(At<void*>(self, 0x10)), record[0]));
        ::nfs::Named<MarkFn>(&::nfs::frontend::SetFlagById_515f20)(At<void*>(self, 0x10), record[0],
                                          1u);
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(At<void*>(self, 0x10)), record[0], chosen == index ? kChosen : kPlain, 1u);

        ::nfs::Named<PrintFn>(&::nfs::str::Format)(
            name, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kTextFormat)), button);
        void* const screen = At<void*>(self, 0x10);
        void* const text = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(screen), ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name));
        void* const label = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(screen),
            ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name), FEObjectKind::Text);
        static_cast<FEString*>(label)->SetConvertedText(
            static_cast<const char*>(captions[index]));
        FEObject::ShowTree(reinterpret_cast<FEObject*>(text));
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(At<void*>(self, 0x10)), ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name), chosen == index ? kChosen : kPlain, 1u);
    }

    // 0x0078D998: the chosen one is picked out by its record.
    ::nfs::CodeAt<PickFn>(0x00515e90u)(
        At<void*>(self, 0x10),
        At<unsigned>(self, 0x2c + static_cast<unsigned>(chosen) * 0xcu));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0078d6d0, nfs::frontend::SetUpDialogButtons_78d6d0);
NFS_DIAGNOSTIC_CODE(0x0078d6d0, nfs::frontend::SetUpDialogButtons_78d6d0);
