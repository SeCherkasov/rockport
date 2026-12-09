#include "game/frontend/language/language_services.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/trackdirection.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ClearSubtree(void* node);
void MarkSubtree(void* node);
void NFS_THISCALL Rebuild_7b1620(void* self);
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* argument);
}  // namespace nfs::frontend
namespace nfs::leaf18 {
int NFS_THISCALL CountMatching_58ae50(void* self);
}  // namespace nfs::leaf18
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::stl {
}  // namespace nfs::stl


// Act, Construct, FindElement, FindKind and others, EA library unit 04.

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
// 0x007AADE0 -- thiscall, bare `ret`.
using Plain7ab370Fn = void NFS_THISCALL(void* self);
// Vtable slot +0x38 of 0x008B7670 -- thiscall, one stack word.
using Act7abb60Fn = void NFS_THISCALL(void* self, unsigned message);
// 0x0056DBE0 -- thiscall, `ret 0x4`: record of the settings by index.
using Record7abfd0Fn = unsigned char* NFS_THISCALL(void* self, int index);
// Flag bits 3 and 6 of [0x0091CF90]+0x12C: the race comes from the event
// (fields +0x190.. of the settings) rather than from settings record 0xB.
bool FromEvent7ac3a0(void* settings) {
    const unsigned flags = At<unsigned>(settings, 0x12c);
    return ((flags >> 3) & 1) != 0 || ((flags >> 6) & 1) != 0;
}

}  // namespace

// 0x007AC4F0, 129 bytes. On 0x9120409E or 0xB5971BF1 flips the direction
// byte: +0x191 of [0x0091CF90] under flag bits 3/6 of +0x12C, else +0x5 of
// settings record 0xB (read and written through two lookups). Then sets
// +0x2A and calls the own slots +0x38 (message) and +0xC. The first stack
// word is unused. thiscall, `ret 0x8`.
void NFS_THISCALL Act_7ac4f0(void* self, unsigned /*first*/,
                             unsigned message) {
    auto* const trackDirection = static_cast<::nfs::frontend::TrackDirection*>(self);
    if (message == 0x9120409eu || message == 0xb5971bf1u) {
        void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
        if (!FromEvent7ac3a0(settings)) {
            const bool reversed = ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(
                                      settings, 0xb)[0x5] == 0;
            ::nfs::CodeAt<Record7abfd0Fn>(0x0056dbe0u)(
                NFS_OBJ(bss_0091CF90, .field_00), 0xb)[0x5] = reversed;
        } else {
            At<unsigned char>(settings, 0x191) =
                At<unsigned char>(settings, 0x191) == 0;
        }
    }
    trackDirection->field_2a = 1;
    Slot<Act7abb60Fn>(self, 0x38)(self, message);
    Slot<Plain7ab370Fn>(self, 0xc)(self);
}
namespace {

// 0x00524850 FEngFindObject -- cdecl, two stack words.
using FindObject7a6900Fn = void*(void* package, unsigned hash);
// 0x00514CC0 FEngSetVisible / 0x00514C70 FEngSetInvisible -- cdecl, one
// stack word.
using Visible7a6900Fn = void(void* object);
// 0x00575B00 -- cdecl, no arguments: the byte at 0x0091D3D0.

}  // namespace


namespace {

// Slot +0x14 of the part list: its first element. thiscall, no stack words.
using First7b1830Fn = void* NFS_THISCALL(void* self);

}  // namespace

namespace {

// 0x004647E0 bSNPrintf -- cdecl, variadic.
using Format7a66d0Fn = int(char* buffer, int size, const char* format, ...);
// 0x005252D0 FEPrintf -- cdecl, variadic.
using Print7a66d0Fn = int (void* package, unsigned object,
                           const char* format, ...);
// 0x0045D3A0 bList::TraversebList -- thiscall, `ret 0x4`.
using Traverse7ab370Fn = int NFS_THISCALL(void* self, void* node);

}  // namespace


// ---------------------------------------------------------------------------
// 0x007B27E0, 672 bytes: slot 8 of the table at 0x008B8054, the refresh of
// a paint screen. thiscall, plain `ret`.
//
// After 0x007A6770 on the viewer at +0x154, an empty list at +0x230 hides
// three widgets and stops. Otherwise the scroller at +0x220 runs slot +0x8,
// and the title 0x78008599 takes a hash chosen by +0x1BC, whether the car
// at +0x148 is 0x301 and the layer count at +0x2E0. The menu at 0x009B9EC0
// is told (0x007AF110) of the current part: for car 0x301 only the part of
// slot +0x14; for 0x303 that one too, with widget 0x2C526172 hidden and the
// title retold; otherwise the part at 0x009BA080, each of the first +0x2E0
// layers at +0x2D4 that is set, and then the slot +0x14 part, the widget
// hidden when there is one layer. The viewer is then fed (0x007B13C0 and
// 0x007A6A40) with the scroller's position and the list's length.


}  // namespace nfs::frontend

NFS_BIND_CODE(0x007ac4f0, nfs::frontend::Act_7ac4f0);
NFS_DIAGNOSTIC_CODE(0x007ac4f0, nfs::frontend::Act_7ac4f0);
