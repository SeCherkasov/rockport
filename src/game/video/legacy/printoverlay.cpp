#include "game/video/vp6/vp6_debug_overlay.h"
#include "platform/imports.h"
#include "core/fill.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"



namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The GDI32 imports, read from their slots: all stdcall.
using CreateDc806d1aFn = void* NFS_STDCALL(void* dc);        // 0x0089005C
using CreateBitmap806d1aFn = void* NFS_STDCALL(int width, int height,
                                               unsigned planes,
                                               unsigned bits,
                                               const void* data);  // 0x54
using Select806d1aFn = void* NFS_STDCALL(void* dc, void* object);  // 0x58
using CreateFont806d1aFn = void* NFS_STDCALL(
    int height, int width, int escapement, int orientation, int weight,
    unsigned italic, unsigned underline, unsigned strikeOut,
    unsigned charSet, unsigned outPrecision, unsigned clipPrecision,
    unsigned quality, unsigned pitchAndFamily, const char* face);  // 0x50
using SetColour806d1aFn = unsigned NFS_STDCALL(void* dc,
                                               unsigned colour);  // 0x4C/48
using SetMode806d1aFn = int NFS_STDCALL(void* dc, int mode);      // 0x44
using BitBlt806d1aFn = int NFS_STDCALL(void* dc, int x, int y, int width,
                                       int height, void* source, int sourceX,
                                       int sourceY, unsigned rop);  // 0x34
using TextOut806d1aFn = int NFS_STDCALL(void* dc, int x, int y,
                                        unsigned options, const void* rect,
                                        const char* text, unsigned length,
                                        const int* spacing);  // 0x30
using GetPixel806d1aFn = unsigned NFS_STDCALL(void* dc, int x,
                                              int y);        // 0x38
using DeleteObject806d1aFn = int NFS_STDCALL(void* object);  // 0x3C
using DeleteDc806d1aFn = int NFS_STDCALL(void* dc);          // 0x40

// The rectangle at [ebp-0x10]: the text box, left and top zero.
struct Rect806d1a {
    int left;
    int top;
    int right;
    int bottom;
};

}  // namespace

// 0x00806D1A, 522 bytes. Prints formatted text into the decoder's luma
// plane as a debug overlay. The text (at most 0x100 bytes, 0x007DF530 over
// a zeroed buffer) is drawn by GDI into a one-bit bitmap eight pixels high
// and eight per character: a memory DC, the bitmap selected into it, an
// eight-pixel font with the empty face name at 0x00890978, text colour 1,
// background 0, transparent mode, the box blacked out (BitBlt 0x42) and the
// text drawn clipped (ExtTextOutA, 4). Every lit pixel, the bitmap read
// bottom row first (GetPixel at x, bottom - y - 1), sets 0xFF at
// [decoder+0x25C] + offset, rows [decoder+0x1B8] apart. The answer is the
// text length when the drawing got that far, else 0. Everything created is
// released in reverse.
// The original leaves the font and the previous font uninitialised on the
// paths where the DC, the bitmap or its selection fail (0x00806DAA,
// 0x00806DC6, 0x00806DD5 all reach the tests at 0x00806EF8); both start
// as zero here, so those paths release nothing further.
// Called by 0x007FFE05 and 0x007FFEB9. Cdecl, variadic, bare `ret`.
int Vp6DebugOverlay::Write(void* decoder, unsigned offset, const char* format,
                           ...) {
    const int lineStride = At<int>(decoder, 0x1b8);
    unsigned char* target = At<unsigned char*>(decoder, 0x25c) + offset;
    char text[0x100];
    ::nfs::FillBlock(text, 0u, sizeof text);
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    ::nfs::str::format::PrintfFormatter::FormatBounded(text, 0x100u, format,
                                               arguments);
    __builtin_va_end(arguments);
    int result = 0;
    Rect806d1a box;
    box.left = 0;
    box.top = 0;
    box.right = static_cast<int>(::nfs::TextLength(text) << 3);
    box.bottom = 8;
    Select806d1aFn* const Select = Global<Select806d1aFn*>(NFS_IMPORT_AT(SelectObject));
    void* const dc = Global<CreateDc806d1aFn*>(NFS_IMPORT_AT(CreateCompatibleDC))(nullptr);
    void* font = nullptr;
    void* previousFont = nullptr;
    if (dc != nullptr) {
        void* const bitmap = Global<CreateBitmap806d1aFn*>(NFS_IMPORT_AT(CreateBitmap))(
            box.right, box.bottom, 1, 1, nullptr);
        if (bitmap != nullptr) {
            void* const previousBitmap = Select(dc, bitmap);
            if (previousBitmap != nullptr) {
                font = Global<CreateFont806d1aFn*>(NFS_IMPORT_AT(CreateFontA))(
                    8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x22,
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
                if (font != nullptr) {
                    previousFont = Select(dc, font);
                    if (previousFont != nullptr) {
                        Select(dc, font);
                        Global<SetColour806d1aFn*>(NFS_IMPORT_AT(SetTextColor))(dc, 1);
                        Global<SetColour806d1aFn*>(NFS_IMPORT_AT(SetBkColor))(dc, 0);
                        Global<SetMode806d1aFn*>(NFS_IMPORT_AT(SetBkMode))(dc, 1);
                        if (Global<BitBlt806d1aFn*>(NFS_IMPORT_AT(BitBlt))(
                                dc, box.left, box.top, box.right,
                                box.bottom, dc, box.left, box.top,
                                0x42) != 0 &&
                            Global<TextOut806d1aFn*>(NFS_IMPORT_AT(ExtTextOutA))(
                                dc, 0, 0, 4, &box, text,
                                ::nfs::TextLength(text), nullptr) != 0) {
                            for (int y = box.top; y < box.bottom; ++y) {
                                for (int x = box.left; x < box.right; ++x) {
                                    if (Global<GetPixel806d1aFn*>(
                                            NFS_IMPORT_AT(GetPixel))(
                                            dc, x, box.bottom - y - 1) !=
                                        0) {
                                        target[x] = 0xff;
                                    }
                                }
                                target += lineStride;
                            }
                            result =
                                static_cast<int>(::nfs::TextLength(text));
                        }
                    }
                }
                Select(dc, previousBitmap);
            }
            Global<DeleteObject806d1aFn*>(NFS_IMPORT_AT(DeleteObject))(bitmap);
        }
    }
    if (font != nullptr) {
        if (previousFont != nullptr) {
            Select(dc, previousFont);
        }
        Global<DeleteObject806d1aFn*>(NFS_IMPORT_AT(DeleteObject))(font);
    }
    if (dc != nullptr) {
        Global<DeleteDc806d1aFn*>(NFS_IMPORT_AT(DeleteDC))(dc);
    }
    return result;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00806d1a, nfs::video::Vp6DebugOverlay::Write);
NFS_DIAGNOSTIC_CODE(0x00806d1a, nfs::video::Vp6DebugOverlay::Write);
