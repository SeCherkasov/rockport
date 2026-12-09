#include "game/frontend/screens/keyboard_keypad_presentation.h"
#include "core/hook.h"
namespace nfs::frontend::keyboard_keypad_entries {
unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Initialize(void* keyboard) {
    return KeyboardKeypadPresentation(static_cast<FEKeyboard*>(keyboard)).Initialize();
}
}
NFS_BIND_CODE(0x0058dae0, nfs::frontend::keyboard_keypad_entries::Initialize);
NFS_DIAGNOSTIC_CODE(0x0058dae0, nfs::frontend::keyboard_keypad_entries::Initialize);
