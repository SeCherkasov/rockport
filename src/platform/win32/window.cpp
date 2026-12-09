#include "platform/window.h"
#include "platform/imports.h"
#include "core/original.h"

namespace nfs::platform::window {

int FormatArguments(char* buffer, const char* format, void* arguments) {
    using Import = int NFS_STDCALL(char*, const char*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(wvsprintfA)))(buffer, format, arguments);
}

unsigned SetPosition(void* window, void* after, int x, int y, int width, int height, unsigned flags) {
    using Import = unsigned NFS_STDCALL(void*, void*, int, int, int, int, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetWindowPos)))(window, after, x, y, width, height, flags);
}

int SetProperty(void* window, int index, int value) {
    using Import = int NFS_STDCALL(void*, int, int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetWindowLongA)))(window, index, value);
}

void* BeginPaint(void* window, void* paint) {
    using Import = void* NFS_STDCALL(void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(BeginPaint)))(window, paint);
}

unsigned EndPaint(void* window, const void* paint) {
    using Import = unsigned NFS_STDCALL(void*, const void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(EndPaint)))(window, paint);
}

unsigned PostMessage(void* window, unsigned message, unsigned first, int second) {
    using Import = unsigned NFS_STDCALL(void*, unsigned, unsigned, int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(PostMessageA)))(window, message, first, second);
}

unsigned IsMinimized(void* window) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(IsIconic)))(window);
}

void PostQuit(int result) {
    using Import = void NFS_STDCALL(int);
    (*reinterpret_cast<Import**>(NFS_IMPORT_AT(PostQuitMessage)))(result);
}

void* CapturePointer(void* window) {
    using Import = void* NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetCapture)))(window);
}

unsigned ReleasePointer() {
    using Import = unsigned NFS_STDCALL();
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(ReleaseCapture)))();
}

int DefaultMessage(void* window, unsigned message, unsigned first, int second) {
    using Import = int NFS_STDCALL(void*, unsigned, unsigned, int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(DefWindowProcA)))(window, message, first, second);
}

unsigned PointerPosition(void* point) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetCursorPos)))(point);
}

unsigned PeekMessage(void* message, void* window, unsigned first, unsigned last, unsigned flags) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned, unsigned, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(PeekMessageA)))(message, window, first, last, flags);
}

int ShowPointer(int visible) {
    using Import = int NFS_STDCALL(int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(ShowCursor)))(visible);
}

int GetMessage(void* message, void* window, unsigned first, unsigned last) {
    using Import = int NFS_STDCALL(void*, void*, unsigned, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetMessageA)))(message, window, first, last);
}

unsigned TranslateMessage(const void* message) {
    using Import = unsigned NFS_STDCALL(const void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(TranslateMessage)))(message);
}

int DispatchMessage(const void* message) {
    using Import = int NFS_STDCALL(const void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(DispatchMessageA)))(message);
}

void* Desktop() {
    using Import = void* NFS_STDCALL();
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetDesktopWindow)))();
}

void* Foreground() {
    using Import = void* NFS_STDCALL();
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetForegroundWindow)))();
}

unsigned PostThreadMessage(unsigned thread, unsigned message, unsigned first, int second) {
    using Import = unsigned NFS_STDCALL(unsigned, unsigned, unsigned, int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(PostThreadMessageA)))(thread, message, first, second);
}

void* LoadIcon(void* module, const void* name) {
    using Import = void* NFS_STDCALL(void*, const void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(LoadIconA)))(module, name);
}

void* LoadPointer(void* module, unsigned name) {
    using Import = void* NFS_STDCALL(void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(LoadCursorA)))(module, name);
}

unsigned short RegisterClass(const void* description) {
    using Import = unsigned short NFS_STDCALL(const void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(RegisterClassExA)))(description);
}

unsigned OuterRect(void* window, void* rectangle) {
    using Import = unsigned NFS_STDCALL(void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetWindowRect)))(window, rectangle);
}

unsigned ClientRect(void* window, void* rectangle) {
    using Import = unsigned NFS_STDCALL(void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetClientRect)))(window, rectangle);
}

int MessageBox(void* window, const char* text, const char* title, unsigned flags) {
    using Import = int NFS_STDCALL(void*, const char*, const char*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(MessageBoxA)))(window, text, title, flags);
}

unsigned AdjustRect(void* rectangle, unsigned style, unsigned menu) {
    using Import = unsigned NFS_STDCALL(void*, unsigned, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(AdjustWindowRect)))(rectangle, style, menu);
}

void* Create(unsigned extendedStyle, const char* className, const char* title, unsigned style, int x, int y, int width, int height, void* parent, void* menu, void* module, void* context) {
    using Import = void* NFS_STDCALL(unsigned, const char*, const char*, unsigned, int, int, int, int, void*, void*, void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(CreateWindowExA)))(extendedStyle, className, title, style, x, y, width, height, parent, menu, module, context);
}

unsigned Update(void* window) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(UpdateWindow)))(window);
}

void* SetPointer(void* pointer) {
    using Import = void* NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetCursor)))(pointer);
}

void* Focus(void* window) {
    using Import = void* NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetFocus)))(window);
}

unsigned BringToFront(void* window) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetForegroundWindow)))(window);
}

unsigned Show(void* window, int mode) {
    using Import = unsigned NFS_STDCALL(void*, int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(ShowWindow)))(window, mode);
}

unsigned Destroy(void* window) {
    RestoreScreenMode();
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(DestroyWindow)))(window);
}

DispatchMessageCallback* CaptureDispatchMessage() {
    return *reinterpret_cast<DispatchMessageCallback**>(NFS_IMPORT_AT(DispatchMessageA));
}

GetMessageCallback* CaptureGetMessage() {
    return *reinterpret_cast<GetMessageCallback**>(NFS_IMPORT_AT(GetMessageA));
}

MessageBoxCallback* CaptureMessageBox() {
    return *reinterpret_cast<MessageBoxCallback**>(NFS_IMPORT_AT(MessageBoxA));
}

PeekMessageCallback* CapturePeekMessage() {
    return *reinterpret_cast<PeekMessageCallback**>(NFS_IMPORT_AT(PeekMessageA));
}

TranslateMessageCallback* CaptureTranslateMessage() {
    return *reinterpret_cast<TranslateMessageCallback**>(NFS_IMPORT_AT(TranslateMessage));
}

}  // namespace nfs::platform::window
