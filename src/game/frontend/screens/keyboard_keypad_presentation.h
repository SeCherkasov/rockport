#pragma once
#include "core/original.h"
#include "game/frontend/text/fekeyboard.h"

namespace nfs::frontend {
// Builds the keyboard's presentation and publishes its existing input target.
// This owner borrows the keyboard; it does not create or destroy the screen.
class KeyboardKeypadPresentation {
public:
    explicit KeyboardKeypadPresentation(FEKeyboard* keyboard) : keyboard_(keyboard) {}
    unsigned Initialize();
private:
    struct Workspace {
        char name[0x20];
        unsigned short caption[0x400];
    };
    static_assert(sizeof(Workspace) == 0x820);
    static_assert(offsetof(Workspace, caption) == 0x20);
    volatile FEKeyboard* Fields() const { return keyboard_; }
    void ConfigureRequest();
    void ConfigureLocale();
    void ResolveControls();
    void BuildKeyWidgets(Workspace& workspace);
    void ApplyLayout();
    void SetCaption(Workspace& workspace);
    unsigned PublishInputTarget();
    void* FindFormattedKey(char* name, unsigned format, unsigned key);
    FEKeyboard* keyboard_;
};
namespace keyboard_keypad_entries {
unsigned NFS_THISCALL Initialize(void* keyboard) asm("nfs_keyboard_keypad_initialize");
}
}  // namespace nfs::frontend
