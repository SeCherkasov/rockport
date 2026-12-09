#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/text_encoding.h"
#include "game/frontend/language/package_text.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/text/fekeyboard.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
}  // namespace nfs::frontend



// UpdateString, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x0057D4B0, 180 bytes. Keyboard string visual: the text object +0x330
// gets bit 0x2 in +0x1C; the typed wide string (+0x64 of +0x3C) is
// narrowed (0x56bb30) into a zeroed 0x96-byte buffer, limit +0x30 -
// +0x32C + 1, and printed into the text with "%s" (0x8941f8, 0x5253b0 on
// the package +0x10). The cursor +0x40 moves (0x524cc0) to x = text width
// (0x515520) + +0x1C of the +0x2C of +0x3C, y = its own second origin
// coordinate (0x514fd0). Thiscall, no stack words, bare ret.
void NFS_THISCALL UpdateString_57d4b0(void* self) {
    auto* const fekeyboard = static_cast<::nfs::frontend::FEKeyboard*>(self);
    using MeasureFn = void(void*, float*, float*);
    using PlaceFn = void(void*, unsigned, unsigned);
    At<unsigned>(fekeyboard->field_330, 0x1c) |= 2u;
    const void* const typed = At<void*>(fekeyboard->field_3c, 0x64);
    char text[0x96];
    ::nfs::FillWords(text, 0u, 0x25);
    At<unsigned short>(text, 0x94) = 0;
    ::nfs::frontend::language::TextEncoding::Narrow(
        text, At<unsigned>(self, 0x30) - At<unsigned>(self, 0x32c) + 1u,
        static_cast<const unsigned short*>(typed));
    FormatObjectText(fekeyboard->field_10,
                                 fekeyboard->field_330,
                                 ImageText(NFS_AT(singleStringFormat)), text);
    float pair[3];
    ::nfs::Named<MeasureFn>(&::nfs::frontend::ElementExtent_515520)(fekeyboard->field_330, &pair[0],
                                   &pair[1]);
    void* const box = At<void*>(fekeyboard->field_3c, 0x2c);
    pair[1] = pair[0] + At<float>(box, 0x1c);
    void* const cursor = fekeyboard->field_40;
    ::nfs::Named<MeasureFn>(&::nfs::frontend::ElementOrigin_514fd0)(cursor, &pair[2], &pair[0]);
    ::nfs::CodeAt<PlaceFn>(0x00524cc0u)(cursor, At<unsigned>(pair, 0x4),
                                 At<unsigned>(pair, 0x0));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057d4b0, nfs::frontend::UpdateString_57d4b0);
NFS_DIAGNOSTIC_CODE(0x0057d4b0, nfs::frontend::UpdateString_57d4b0);
