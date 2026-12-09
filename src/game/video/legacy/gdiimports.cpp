#include "core/hook.h"
#include "platform/imports.h"
#include "core/original.h"

// Import thunks of GDI32.dll: six bytes of `jmp DWORD PTR ds:<IAT slot>`
// each. No code calls the thunks; the same slots are read directly by the
// print overlay (src/game/video/legacy/printoverlay.cpp), which places them here.
// Each body reads the slot at every call and calls through it with the
// import's documented arguments, all stdcall (WINAPI), so the import clears
// the words exactly as it does behind the original jump. Answers are kept
// word-wide so eax passes through untouched.

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x008620BC, 6 bytes. SetTextColor (slot 0x0089004C): dc, colour; answers
// the previous colour. stdcall, two words.
using SetTextColor8620bcFn = unsigned NFS_STDCALL(void* dc, unsigned colour);

unsigned NFS_STDCALL SetTextColor_8620bc(void* dc, unsigned colour) {
    return Global<SetTextColor8620bcFn*>(NFS_IMPORT_AT(SetTextColor))(dc, colour);
}

// 0x008620C2, 6 bytes. CreateFontA (slot 0x00890050): height, width,
// escapement, orientation, weight, italic, underline, strike-out, charset,
// output precision, clip precision, quality, pitch and family, face name.
// stdcall, fourteen words.
using CreateFont8620c2Fn = void* NFS_STDCALL(
    int height, int width, int escapement, int orientation, int weight,
    unsigned italic, unsigned underline, unsigned strike, unsigned charset,
    unsigned out_precision, unsigned clip_precision, unsigned quality,
    unsigned pitch, const char* face);

void* NFS_STDCALL CreateFontA_8620c2(
    int height, int width, int escapement, int orientation, int weight,
    unsigned italic, unsigned underline, unsigned strike, unsigned charset,
    unsigned out_precision, unsigned clip_precision, unsigned quality,
    unsigned pitch, const char* face) {
    return Global<CreateFont8620c2Fn*>(NFS_IMPORT_AT(CreateFontA))(
        height, width, escapement, orientation, weight, italic, underline,
        strike, charset, out_precision, clip_precision, quality, pitch,
        face);
}

// 0x008620C8, 6 bytes. CreateBitmap (slot 0x00890054): width, height,
// planes, bits per pixel, bits. stdcall, five words.
using CreateBitmap8620c8Fn = void* NFS_STDCALL(int width, int height,
                                               unsigned planes,
                                               unsigned bits,
                                               const void* data);

void* NFS_STDCALL CreateBitmap_8620c8(int width, int height,
                                      unsigned planes, unsigned bits,
                                      const void* data) {
    return Global<CreateBitmap8620c8Fn*>(NFS_IMPORT_AT(CreateBitmap))(width, height, planes,
                                                      bits, data);
}

// 0x008620CE, 6 bytes. SelectObject (slot 0x00890058): dc, object; answers
// the previous object. stdcall, two words.
using SelectObject8620ceFn = void* NFS_STDCALL(void* dc, void* object);

void* NFS_STDCALL SelectObject_8620ce(void* dc, void* object) {
    return Global<SelectObject8620ceFn*>(NFS_IMPORT_AT(SelectObject))(dc, object);
}

// 0x008620D4, 6 bytes. CreateCompatibleDC (slot 0x0089005C): dc. stdcall,
// one word.
using CreateDc8620d4Fn = void* NFS_STDCALL(void* dc);

void* NFS_STDCALL CreateCompatibleDC_8620d4(void* dc) {
    return Global<CreateDc8620d4Fn*>(NFS_IMPORT_AT(CreateCompatibleDC))(dc);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008620bc, nfs::video::SetTextColor_8620bc);
NFS_DIAGNOSTIC_CODE(0x008620bc, nfs::video::SetTextColor_8620bc);
NFS_BIND_CODE(0x008620c2, nfs::video::CreateFontA_8620c2);
NFS_DIAGNOSTIC_CODE(0x008620c2, nfs::video::CreateFontA_8620c2);
NFS_BIND_CODE(0x008620c8, nfs::video::CreateBitmap_8620c8);
NFS_DIAGNOSTIC_CODE(0x008620c8, nfs::video::CreateBitmap_8620c8);
NFS_BIND_CODE(0x008620ce, nfs::video::SelectObject_8620ce);
NFS_DIAGNOSTIC_CODE(0x008620ce, nfs::video::SelectObject_8620ce);
NFS_BIND_CODE(0x008620d4, nfs::video::CreateCompatibleDC_8620d4);
NFS_DIAGNOSTIC_CODE(0x008620d4, nfs::video::CreateCompatibleDC_8620d4);
