#include "game/input/platform/compatibility.h"
#include "core/hook.h"
#include "platform/input.h"

// Legacy entries preserve their original ABI and delegate native work to platform services.

namespace nfs::input {

// userimports compatibility entries.
// 0x00862050, 6 bytes. GetKeyState (slot 0x00890360): virtual key;
// answers the state in the low half. stdcall, one word.
unsigned NFS_STDCALL GetKeyState_862050(int key) {
    return ::nfs::platform::input::KeyStateWord(key);
}

// 0x00862056, 6 bytes. MapVirtualKeyExA (slot 0x00890364): code, map
// type, keyboard layout. stdcall, three words.
unsigned NFS_STDCALL MapVirtualKeyExA_862056(unsigned code, unsigned type,
                                             void* layout) {
    return ::nfs::platform::input::MapKeyForLayout(code, type, layout);
}

// 0x0086205C, 6 bytes. GetKeyboardLayout (slot 0x00890368): thread id.
// stdcall, one word.
void* NFS_STDCALL GetKeyboardLayout_86205c(unsigned thread) {
    return ::nfs::platform::input::KeyboardLayout(thread);
}

// userimports2 compatibility entries.
// 0x007E87FC, 6 bytes. ToUnicode (slot 0x00890398): virtual key, scan
// code, key state, buffer, buffer size, flags. stdcall, six words.
int NFS_STDCALL ToUnicode_7e87fc(unsigned key, unsigned scan,
                                 const unsigned char* state,
                                 wchar_t* buffer, int size, unsigned flags) {
    return ::nfs::platform::input::KeyText(
        key, scan, state, buffer, size, flags);
}

// 0x007E8802, 6 bytes. MapVirtualKeyA (slot 0x00890394): code, map type.
// stdcall, two words.
unsigned NFS_STDCALL MapVirtualKeyA_7e8802(unsigned code, unsigned type) {
    return ::nfs::platform::input::MapKey(code, type);
}

// dinputimport compatibility entries.
// 0x007E87F0, 6 bytes. DirectInput8Create (dinput8.dll, slot 0x0089001C):
// module instance, version, interface id, interface out, outer unknown;
// answers the HRESULT. stdcall, five words.

long NFS_STDCALL DirectInput8Create_7e87f0(void* instance, unsigned version,
                                           const void* iid, void** out,
                                           void* outer) {
    return ::nfs::platform::input::OpenDriver(instance, version, iid, out,
                                                outer);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x00862050, nfs::input::GetKeyState_862050);
NFS_DIAGNOSTIC_CODE(0x00862050, nfs::input::GetKeyState_862050);
NFS_BIND_CODE(0x00862056, nfs::input::MapVirtualKeyExA_862056);
NFS_DIAGNOSTIC_CODE(0x00862056, nfs::input::MapVirtualKeyExA_862056);
NFS_BIND_CODE(0x0086205c, nfs::input::GetKeyboardLayout_86205c);
NFS_DIAGNOSTIC_CODE(0x0086205c, nfs::input::GetKeyboardLayout_86205c);
NFS_BIND_CODE(0x007e87fc, nfs::input::ToUnicode_7e87fc);
NFS_DIAGNOSTIC_CODE(0x007e87fc, nfs::input::ToUnicode_7e87fc);
NFS_BIND_CODE(0x007e8802, nfs::input::MapVirtualKeyA_7e8802);
NFS_DIAGNOSTIC_CODE(0x007e8802, nfs::input::MapVirtualKeyA_7e8802);
NFS_BIND_CODE(0x007e87f0, nfs::input::DirectInput8Create_7e87f0);
NFS_DIAGNOSTIC_CODE(0x007e87f0, nfs::input::DirectInput8Create_7e87f0);
