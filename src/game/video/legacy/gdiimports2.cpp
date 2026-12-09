#include "core/hook.h"
#include "platform/imports.h"
#include "core/original.h"

// The rest of the GDI32.dll import thunks, 0x00862092..0x008620BB, just
// before the ones in video/gdiimports.cpp (belongs next to it): six bytes
// of `jmp DWORD PTR ds:<IAT slot>` each. No code calls the thunks; the
// same slots are read directly by the print overlay
// (src/game/video/legacy/printoverlay.cpp), which places them here. Each body
// reads the slot at every call and calls through it with the import's
// documented arguments, all stdcall (WINAPI), and compiles to the bare
// `jmp *<slot>` (checked in objdump). Answers are kept word-wide so eax
// passes through untouched.

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// dc (or object), a word: two words.
using DcWordFn = unsigned NFS_STDCALL(void* dc, unsigned value);
// one handle.
using HandleFn = unsigned NFS_STDCALL(void* handle);

}  // namespace

// 0x00862092, 6 bytes. DeleteDC (slot 0x00890040): dc. stdcall, one word.
unsigned NFS_STDCALL DeleteDC_862092(void* dc) {
    return Global<HandleFn*>(NFS_IMPORT_AT(DeleteDC))(dc);
}

// 0x00862098, 6 bytes. DeleteObject (slot 0x0089003C): object. stdcall,
// one word.
unsigned NFS_STDCALL DeleteObject_862098(void* object) {
    return Global<HandleFn*>(NFS_IMPORT_AT(DeleteObject))(object);
}

// 0x0086209E, 6 bytes. GetPixel (slot 0x00890038): dc, x, y; answers the
// colour. stdcall, three words.
unsigned NFS_STDCALL GetPixel_86209e(void* dc, int x, int y) {
    return Global<unsigned NFS_STDCALL (*)(void*, int, int)>(NFS_IMPORT_AT(GetPixel))(
        dc, x, y);
}

// 0x008620A4, 6 bytes. ExtTextOutA (slot 0x00890030): dc, x, y, options,
// clip rectangle, text, its length, spacing array. stdcall, eight words.
using TextOut8620a4Fn = unsigned NFS_STDCALL(void* dc, int x, int y,
                                             unsigned options,
                                             const void* rect,
                                             const char* text,
                                             unsigned length,
                                             const int* spacing);

unsigned NFS_STDCALL ExtTextOutA_8620a4(void* dc, int x, int y,
                                        unsigned options, const void* rect,
                                        const char* text, unsigned length,
                                        const int* spacing) {
    return Global<TextOut8620a4Fn*>(NFS_IMPORT_AT(ExtTextOutA))(dc, x, y, options, rect,
                                                 text, length, spacing);
}

// 0x008620AA, 6 bytes. BitBlt (slot 0x00890034): destination dc, x, y,
// width, height, source dc, source x, source y, raster op. stdcall, nine
// words.
using BitBlt8620aaFn = unsigned NFS_STDCALL(void* dc, int x, int y,
                                            int width, int height,
                                            void* source, int sx, int sy,
                                            unsigned rop);

unsigned NFS_STDCALL BitBlt_8620aa(void* dc, int x, int y, int width,
                                   int height, void* source, int sx,
                                   int sy, unsigned rop) {
    return Global<BitBlt8620aaFn*>(NFS_IMPORT_AT(BitBlt))(dc, x, y, width, height,
                                                source, sx, sy, rop);
}

// 0x008620B0, 6 bytes. SetBkMode (slot 0x00890044): dc, mode; answers
// the previous mode. stdcall, two words.
unsigned NFS_STDCALL SetBkMode_8620b0(void* dc, unsigned mode) {
    return Global<DcWordFn*>(NFS_IMPORT_AT(SetBkMode))(dc, mode);
}

// 0x008620B6, 6 bytes. SetBkColor (slot 0x00890048): dc, colour; answers
// the previous colour. stdcall, two words.
unsigned NFS_STDCALL SetBkColor_8620b6(void* dc, unsigned colour) {
    return Global<DcWordFn*>(NFS_IMPORT_AT(SetBkColor))(dc, colour);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00862092, nfs::video::DeleteDC_862092);
NFS_DIAGNOSTIC_CODE(0x00862092, nfs::video::DeleteDC_862092);
NFS_BIND_CODE(0x00862098, nfs::video::DeleteObject_862098);
NFS_DIAGNOSTIC_CODE(0x00862098, nfs::video::DeleteObject_862098);
NFS_BIND_CODE(0x0086209e, nfs::video::GetPixel_86209e);
NFS_DIAGNOSTIC_CODE(0x0086209e, nfs::video::GetPixel_86209e);
NFS_BIND_CODE(0x008620a4, nfs::video::ExtTextOutA_8620a4);
NFS_DIAGNOSTIC_CODE(0x008620a4, nfs::video::ExtTextOutA_8620a4);
NFS_BIND_CODE(0x008620aa, nfs::video::BitBlt_8620aa);
NFS_DIAGNOSTIC_CODE(0x008620aa, nfs::video::BitBlt_8620aa);
NFS_BIND_CODE(0x008620b0, nfs::video::SetBkMode_8620b0);
NFS_DIAGNOSTIC_CODE(0x008620b0, nfs::video::SetBkMode_8620b0);
NFS_BIND_CODE(0x008620b6, nfs::video::SetBkColor_8620b6);
NFS_DIAGNOSTIC_CODE(0x008620b6, nfs::video::SetBkColor_8620b6);
