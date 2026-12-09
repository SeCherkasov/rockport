#include "platform/window.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"

// Import thunks of USER32.dll: six bytes of `jmp DWORD PTR ds:<IAT slot>`
// each. No code calls the thunks; the game reads the same slots directly
// from its window procedure and message pump (frontend/windowproc.cpp,
// frontend/messagepump.cpp), which places them here. Each body reads the
// slot at every call and calls through it with the import's documented
// arguments, all stdcall (WINAPI), so the import clears the words exactly
// as it does behind the original jump. Answers are kept word-wide so eax
// passes through untouched.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007E8826, 6 bytes. GetMessageA (slot 0x00890354): message, window,
// first and last filter. stdcall, four words.
using GetMessage7e8826Fn = int NFS_STDCALL(void* message, void* window,
                                           unsigned first, unsigned last);

int NFS_STDCALL GetMessageA_7e8826(void* message, void* window,
                                   unsigned first, unsigned last) {
    return ::nfs::platform::window::GetMessage(message, window, first,
                                                    last);
}

// 0x007E882C, 6 bytes. ShowCursor (slot 0x00890350): show flag; answers
// the display counter. stdcall, one word.
using ShowCursor7e882cFn = int NFS_STDCALL(int show);

int NFS_STDCALL ShowCursor_7e882c(int show) {
    return ::nfs::platform::window::ShowPointer(show);
}

// 0x007E8832, 6 bytes. PeekMessageA (slot 0x0089034C): message, window,
// first and last filter, remove flags. stdcall, five words.
using PeekMessage7e8832Fn = int NFS_STDCALL(void* message, void* window,
                                            unsigned first, unsigned last,
                                            unsigned remove);

int NFS_STDCALL PeekMessageA_7e8832(void* message, void* window,
                                    unsigned first, unsigned last,
                                    unsigned remove) {
    return ::nfs::platform::window::PeekMessage(message, window, first,
                                                     last, remove);
}

// 0x007E8838, 6 bytes. GetCursorPos (slot 0x00890348): point out.
// stdcall, one word.
using GetCursorPos7e8838Fn = int NFS_STDCALL(void* point);

int NFS_STDCALL GetCursorPos_7e8838(void* point) {
    return ::nfs::platform::window::PointerPosition(point);
}

// 0x007E883E, 6 bytes. wvsprintfA (slot 0x00890344): buffer, format,
// argument list. stdcall, three words.
using Wvsprintf7e883eFn = int NFS_STDCALL(char* buffer, const char* format,
                                          void* arguments);

int NFS_STDCALL wvsprintfA_7e883e(char* buffer, const char* format,
                                  void* arguments) {
    return Global<Wvsprintf7e883eFn*>(NFS_IMPORT_AT(wvsprintfA))(buffer, format,
                                                   arguments);
}

// 0x007E8844, 6 bytes. DefWindowProcA (slot 0x00890340): window, message,
// wparam, lparam. stdcall, four words.
using DefWindowProc7e8844Fn = long NFS_STDCALL(void* window,
                                               unsigned message,
                                               unsigned wparam, long lparam);

long NFS_STDCALL DefWindowProcA_7e8844(void* window, unsigned message,
                                       unsigned wparam, long lparam) {
    return ::nfs::platform::window::DefaultMessage(window, message,
                                                       wparam, lparam);
}

// 0x007E884A, 6 bytes. ReleaseCapture (slot 0x0089033C). stdcall, no
// words.
using ReleaseCapture7e884aFn = int NFS_STDCALL();

int NFS_STDCALL ReleaseCapture_7e884a() {
    return ::nfs::platform::window::ReleasePointer();
}

// 0x007E8850, 6 bytes. SetCapture (slot 0x00890338): window; answers the
// previous capture window. stdcall, one word.
using SetCapture7e8850Fn = void* NFS_STDCALL(void* window);

void* NFS_STDCALL SetCapture_7e8850(void* window) {
    return ::nfs::platform::window::CapturePointer(window);
}

// 0x007E8856, 6 bytes. PostQuitMessage (slot 0x00890334): exit code; no
// answer. stdcall, one word.
using PostQuitMessage7e8856Fn = void NFS_STDCALL(int code);

void NFS_STDCALL PostQuitMessage_7e8856(int code) {
    ::nfs::platform::window::PostQuit(code);
}

// 0x007E885C, 6 bytes. IsIconic (slot 0x00890330): window. stdcall, one
// word.
using IsIconic7e885cFn = int NFS_STDCALL(void* window);

int NFS_STDCALL IsIconic_7e885c(void* window) {
    return ::nfs::platform::window::IsMinimized(window);
}

// 0x007E8862, 6 bytes. PostMessageA (slot 0x0089032C): window, message,
// wparam, lparam. stdcall, four words.
using PostMessage7e8862Fn = int NFS_STDCALL(void* window, unsigned message,
                                            unsigned wparam, long lparam);

int NFS_STDCALL PostMessageA_7e8862(void* window, unsigned message,
                                    unsigned wparam, long lparam) {
    return ::nfs::platform::window::PostMessage(window, message,
                                                     wparam, lparam);
}

// 0x007E8868, 6 bytes. EndPaint (slot 0x00890328): window, paint record.
// stdcall, two words.
using EndPaint7e8868Fn = int NFS_STDCALL(void* window, const void* paint);

int NFS_STDCALL EndPaint_7e8868(void* window, const void* paint) {
    return ::nfs::platform::window::EndPaint(window, paint);
}

// 0x007E886E, 6 bytes. BeginPaint (slot 0x00890324): window, paint record
// out; answers the device context. stdcall, two words.
using BeginPaint7e886eFn = void* NFS_STDCALL(void* window, void* paint);

void* NFS_STDCALL BeginPaint_7e886e(void* window, void* paint) {
    return ::nfs::platform::window::BeginPaint(window, paint);
}

// 0x007E8874, 6 bytes. SetWindowLongA (slot 0x00890320): window, index,
// value; answers the previous value. stdcall, three words.
using SetWindowLong7e8874Fn = long NFS_STDCALL(void* window, int index,
                                               long value);

long NFS_STDCALL SetWindowLongA_7e8874(void* window, int index, long value) {
    return ::nfs::platform::window::SetProperty(window, index, value);
}

// 0x007E887A, 6 bytes. SetWindowPos (slot 0x0089031C): window, insert
// after, x, y, width, height, flags. stdcall, seven words.
using SetWindowPos7e887aFn = int NFS_STDCALL(void* window, void* after,
                                             int x, int y, int width,
                                             int height, unsigned flags);

int NFS_STDCALL SetWindowPos_7e887a(void* window, void* after, int x, int y,
                                    int width, int height, unsigned flags) {
    return ::nfs::platform::window::SetPosition(window, after, x, y,
                                                      width, height, flags);
}

// 0x007E8880, 6 bytes. DestroyWindow (slot 0x008903BC): window. stdcall,
// one word.
using DestroyWindow7e8880Fn = int NFS_STDCALL(void* window);

int NFS_STDCALL DestroyWindow_7e8880(void* window) {
    return ::nfs::platform::window::Destroy(window);
}

// 0x007E8886, 6 bytes. ShowWindow (slot 0x008903B8): window, show
// command. stdcall, two words.
using ShowWindow7e8886Fn = int NFS_STDCALL(void* window, int command);

int NFS_STDCALL ShowWindow_7e8886(void* window, int command) {
    return ::nfs::platform::window::Show(window, command);
}

// 0x007E888C, 6 bytes. SetForegroundWindow (slot 0x008903B4): window.
// stdcall, one word.
using SetForeground7e888cFn = int NFS_STDCALL(void* window);

int NFS_STDCALL SetForegroundWindow_7e888c(void* window) {
    return ::nfs::platform::window::BringToFront(window);
}

// 0x007E8892, 6 bytes. SetFocus (slot 0x008903B0): window; answers the
// window that had the focus. stdcall, one word.
using SetFocus7e8892Fn = void* NFS_STDCALL(void* window);

void* NFS_STDCALL SetFocus_7e8892(void* window) {
    return ::nfs::platform::window::Focus(window);
}

// 0x007E8898, 6 bytes. SetCursor (slot 0x008903AC): cursor; answers the
// previous cursor. stdcall, one word.
using SetCursor7e8898Fn = void* NFS_STDCALL(void* cursor);

void* NFS_STDCALL SetCursor_7e8898(void* cursor) {
    return ::nfs::platform::window::SetPointer(cursor);
}

// 0x007E889E, 6 bytes. UpdateWindow (slot 0x008903A8): window. stdcall,
// one word.
using UpdateWindow7e889eFn = int NFS_STDCALL(void* window);

int NFS_STDCALL UpdateWindow_7e889e(void* window) {
    return ::nfs::platform::window::Update(window);
}

// 0x007E88A4, 6 bytes. CreateWindowExA (slot 0x008903A4): extended style,
// class name, window name, style, x, y, width, height, parent, menu,
// instance, creation parameter; answers the window. stdcall, twelve words.
using CreateWindow7e88a4Fn = void* NFS_STDCALL(
    unsigned ex_style, const char* class_name, const char* window_name,
    unsigned style, int x, int y, int width, int height, void* parent,
    void* menu, void* instance, void* parameter);

void* NFS_STDCALL CreateWindowExA_7e88a4(
    unsigned ex_style, const char* class_name, const char* window_name,
    unsigned style, int x, int y, int width, int height, void* parent,
    void* menu, void* instance, void* parameter) {
    return ::nfs::platform::window::Create(
        ex_style, class_name, window_name, style, x, y, width, height,
        parent, menu, instance, parameter);
}

// 0x007E88AA, 6 bytes. AdjustWindowRect (slot 0x008903A0): rectangle,
// style, menu flag. stdcall, three words.
using AdjustWindowRect7e88aaFn = int NFS_STDCALL(void* rect, unsigned style,
                                                 int menu);

int NFS_STDCALL AdjustWindowRect_7e88aa(void* rect, unsigned style,
                                        int menu) {
    return ::nfs::platform::window::AdjustRect(rect, style, menu);
}

// 0x007E88B0, 6 bytes. RegisterClassExA (slot 0x00890388): class record;
// answers the atom (word-wide here). stdcall, one word.
using RegisterClass7e88b0Fn = unsigned NFS_STDCALL(const void* record);

unsigned NFS_STDCALL RegisterClassExA_7e88b0(const void* record) {
    return ::nfs::platform::window::RegisterClass(record);
}

// 0x007E88B6, 6 bytes. LoadCursorA (slot 0x00890384): instance, name.
// stdcall, two words.
using LoadCursor7e88b6Fn = void* NFS_STDCALL(void* instance,
                                             const char* name);

void* NFS_STDCALL LoadCursorA_7e88b6(void* instance, const char* name) {
    return ::nfs::platform::window::LoadPointer(instance, reinterpret_cast<unsigned>(name));
}

// 0x007E88BC, 6 bytes. LoadIconA (slot 0x00890380): instance, name.
// stdcall, two words.
using LoadIcon7e88bcFn = void* NFS_STDCALL(void* instance, const char* name);

void* NFS_STDCALL LoadIconA_7e88bc(void* instance, const char* name) {
    return ::nfs::platform::window::LoadIcon(instance, name);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007e8826, nfs::frontend::GetMessageA_7e8826);
NFS_DIAGNOSTIC_CODE(0x007e8826, nfs::frontend::GetMessageA_7e8826);
NFS_BIND_CODE(0x007e882c, nfs::frontend::ShowCursor_7e882c);
NFS_DIAGNOSTIC_CODE(0x007e882c, nfs::frontend::ShowCursor_7e882c);
NFS_BIND_CODE(0x007e8832, nfs::frontend::PeekMessageA_7e8832);
NFS_DIAGNOSTIC_CODE(0x007e8832, nfs::frontend::PeekMessageA_7e8832);
NFS_BIND_CODE(0x007e8838, nfs::frontend::GetCursorPos_7e8838);
NFS_DIAGNOSTIC_CODE(0x007e8838, nfs::frontend::GetCursorPos_7e8838);
NFS_BIND_CODE(0x007e883e, nfs::frontend::wvsprintfA_7e883e);
NFS_DIAGNOSTIC_CODE(0x007e883e, nfs::frontend::wvsprintfA_7e883e);
NFS_BIND_CODE(0x007e8844, nfs::frontend::DefWindowProcA_7e8844);
NFS_DIAGNOSTIC_CODE(0x007e8844, nfs::frontend::DefWindowProcA_7e8844);
NFS_BIND_CODE(0x007e884a, nfs::frontend::ReleaseCapture_7e884a);
NFS_DIAGNOSTIC_CODE(0x007e884a, nfs::frontend::ReleaseCapture_7e884a);
NFS_BIND_CODE(0x007e8850, nfs::frontend::SetCapture_7e8850);
NFS_DIAGNOSTIC_CODE(0x007e8850, nfs::frontend::SetCapture_7e8850);
NFS_BIND_CODE(0x007e8856, nfs::frontend::PostQuitMessage_7e8856);
NFS_DIAGNOSTIC_CODE(0x007e8856, nfs::frontend::PostQuitMessage_7e8856);
NFS_BIND_CODE(0x007e885c, nfs::frontend::IsIconic_7e885c);
NFS_DIAGNOSTIC_CODE(0x007e885c, nfs::frontend::IsIconic_7e885c);
NFS_BIND_CODE(0x007e8862, nfs::frontend::PostMessageA_7e8862);
NFS_DIAGNOSTIC_CODE(0x007e8862, nfs::frontend::PostMessageA_7e8862);
NFS_BIND_CODE(0x007e8868, nfs::frontend::EndPaint_7e8868);
NFS_DIAGNOSTIC_CODE(0x007e8868, nfs::frontend::EndPaint_7e8868);
NFS_BIND_CODE(0x007e886e, nfs::frontend::BeginPaint_7e886e);
NFS_DIAGNOSTIC_CODE(0x007e886e, nfs::frontend::BeginPaint_7e886e);
NFS_BIND_CODE(0x007e8874, nfs::frontend::SetWindowLongA_7e8874);
NFS_DIAGNOSTIC_CODE(0x007e8874, nfs::frontend::SetWindowLongA_7e8874);
NFS_BIND_CODE(0x007e887a, nfs::frontend::SetWindowPos_7e887a);
NFS_DIAGNOSTIC_CODE(0x007e887a, nfs::frontend::SetWindowPos_7e887a);
NFS_BIND_CODE(0x007e8880, nfs::frontend::DestroyWindow_7e8880);
NFS_DIAGNOSTIC_CODE(0x007e8880, nfs::frontend::DestroyWindow_7e8880);
NFS_BIND_CODE(0x007e8886, nfs::frontend::ShowWindow_7e8886);
NFS_DIAGNOSTIC_CODE(0x007e8886, nfs::frontend::ShowWindow_7e8886);
NFS_BIND_CODE(0x007e888c, nfs::frontend::SetForegroundWindow_7e888c);
NFS_DIAGNOSTIC_CODE(0x007e888c, nfs::frontend::SetForegroundWindow_7e888c);
NFS_BIND_CODE(0x007e8892, nfs::frontend::SetFocus_7e8892);
NFS_DIAGNOSTIC_CODE(0x007e8892, nfs::frontend::SetFocus_7e8892);
NFS_BIND_CODE(0x007e8898, nfs::frontend::SetCursor_7e8898);
NFS_DIAGNOSTIC_CODE(0x007e8898, nfs::frontend::SetCursor_7e8898);
NFS_BIND_CODE(0x007e889e, nfs::frontend::UpdateWindow_7e889e);
NFS_DIAGNOSTIC_CODE(0x007e889e, nfs::frontend::UpdateWindow_7e889e);
NFS_BIND_CODE(0x007e88a4, nfs::frontend::CreateWindowExA_7e88a4);
NFS_DIAGNOSTIC_CODE(0x007e88a4, nfs::frontend::CreateWindowExA_7e88a4);
NFS_BIND_CODE(0x007e88aa, nfs::frontend::AdjustWindowRect_7e88aa);
NFS_DIAGNOSTIC_CODE(0x007e88aa, nfs::frontend::AdjustWindowRect_7e88aa);
NFS_BIND_CODE(0x007e88b0, nfs::frontend::RegisterClassExA_7e88b0);
NFS_DIAGNOSTIC_CODE(0x007e88b0, nfs::frontend::RegisterClassExA_7e88b0);
NFS_BIND_CODE(0x007e88b6, nfs::frontend::LoadCursorA_7e88b6);
NFS_DIAGNOSTIC_CODE(0x007e88b6, nfs::frontend::LoadCursorA_7e88b6);
NFS_BIND_CODE(0x007e88bc, nfs::frontend::LoadIconA_7e88bc);
NFS_DIAGNOSTIC_CODE(0x007e88bc, nfs::frontend::LoadIconA_7e88bc);
