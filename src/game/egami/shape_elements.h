#pragma once

namespace nfs::egami {

enum class ShapeElementKind : unsigned { Image = 2, Palette = 4, Pivot = 0x10, Origin = 0x20 };

unsigned char* FindShapeElement(void* shape, ShapeElementKind kind);
unsigned PaletteDescriptorElementSize(const void* descriptor);

}  // namespace nfs::egami
