#pragma once

#include "platform/legacy_abi.h"

namespace nfs::platform::window {

// Apply the persisted screen mode without changing the render resolution.
bool ApplyScreenMode(void* window, unsigned width, unsigned height);
void RestoreScreenMode();

// Compatibility services for the existing 32-bit game. Handles and native
// request records are opaque; the backend preserves their binary contracts.
// Format an opaque native argument list without changing format semantics.
int FormatArguments(char* buffer, const char* format, void* arguments);

unsigned SetPosition(void* window, void* after, int x, int y, int width, int height, unsigned flags);
int SetProperty(void* window, int index, int value);
void* BeginPaint(void* window, void* paint);
unsigned EndPaint(void* window, const void* paint);
unsigned PostMessage(void* window, unsigned message, unsigned first, int second);
unsigned IsMinimized(void* window);
void PostQuit(int result);
void* CapturePointer(void* window);
unsigned ReleasePointer();
int DefaultMessage(void* window, unsigned message, unsigned first, int second);
unsigned PointerPosition(void* point);
unsigned PeekMessage(void* message, void* window, unsigned first, unsigned last, unsigned flags);
int ShowPointer(int visible);
int GetMessage(void* message, void* window, unsigned first, unsigned last);
unsigned TranslateMessage(const void* message);
int DispatchMessage(const void* message);
void* Desktop();
void* Foreground();
unsigned PostThreadMessage(unsigned thread, unsigned message, unsigned first, int second);
void* LoadIcon(void* module, const void* name);
void* LoadPointer(void* module, unsigned name);
unsigned short RegisterClass(const void* description);
unsigned OuterRect(void* window, void* rectangle);
unsigned ClientRect(void* window, void* rectangle);
int MessageBox(void* window, const char* text, const char* title, unsigned flags);
unsigned AdjustRect(void* rectangle, unsigned style, unsigned menu);
void* Create(unsigned extendedStyle, const char* className, const char* title, unsigned style, int x, int y, int width, int height, void* parent, void* menu, void* module, void* context);
unsigned Update(void* window);
void* SetPointer(void* pointer);
void* Focus(void* window);
unsigned BringToFront(void* window);
unsigned Show(void* window, int mode);
unsigned Destroy(void* window);

using DispatchMessageCallback = int NFS_PLATFORM_CALL(const void*);
DispatchMessageCallback* CaptureDispatchMessage();

using GetMessageCallback = int NFS_PLATFORM_CALL(void*, void*, unsigned, unsigned);
GetMessageCallback* CaptureGetMessage();

using MessageBoxCallback = int NFS_PLATFORM_CALL(void*, const char*, const char*, unsigned);
MessageBoxCallback* CaptureMessageBox();

using PeekMessageCallback = unsigned NFS_PLATFORM_CALL(void*, void*, unsigned, unsigned, unsigned);
PeekMessageCallback* CapturePeekMessage();

using TranslateMessageCallback = unsigned NFS_PLATFORM_CALL(const void*);
TranslateMessageCallback* CaptureTranslateMessage();

}  // namespace nfs::platform::window
