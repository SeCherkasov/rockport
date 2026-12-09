#include "game/egami/shape_layout.h"

#include <cstddef>

#include "core/hook.h"
#include "core/original.h"
#include "game/egami/image_descriptor.h"

namespace nfs::sweep53 {
unsigned NFS_THISCALL LoadDescription_7ea9a0(void* element, const void* descriptor);
}

namespace nfs::egami {
unsigned Measure_7e9bf0(const void* descriptor);
int SizeOf_7e9d50(const void* descriptor);
void NFS_THISCALL Fill_7e9f70(void* element, const void* descriptor);
void NFS_THISCALL Fill_7ea050(void* element, const void* descriptor);
void NFS_THISCALL Fill_7ea130(void* element, const void* descriptor);
void NFS_THISCALL Fill_7ea1f0(void* element, const void* descriptor);
void NFS_THISCALL ApplyFlags_7e9ef0(void* element, const void* descriptor);

namespace {

struct __attribute__((may_alias)) ShapeElementHeader {
    volatile unsigned char kind;
    std::byte unk_01[3];
    volatile unsigned nextDistance;
    volatile unsigned payloadDistance;
    volatile unsigned payloadBytes;
};
static_assert(sizeof(ShapeElementHeader) == 0x10);
static_assert(offsetof(ShapeElementHeader, nextDistance) == 0x4);
static_assert(offsetof(ShapeElementHeader, payloadDistance) == 0x8);
static_assert(offsetof(ShapeElementHeader, payloadBytes) == 0xc);

ShapeElementHeader* Header(unsigned address) {
    return reinterpret_cast<ShapeElementHeader*>(address);
}

unsigned ElementFlagsByte(const ImageDescriptor& descriptor) {
    return *reinterpret_cast<const volatile unsigned char*>(&descriptor.flags);
}

void Link(unsigned previous, unsigned next) {
    if (previous != 0u) {
        Header(previous)->nextDistance = next != 0u ? next - previous : 0u;
    }
}

}  // namespace

// 0x007EABB0: cdecl, two stack words. Each builder uses the descriptor as a
// borrowed input. Keep each flag read at its original width and after any
// preceding write, since the descriptor can alias the destination storage.
void ShapeLayout::Write(void* block, const ImageDescriptor* descriptor) {
    unsigned cursor = reinterpret_cast<unsigned>(block);
    unsigned previous = 0u;

    if ((ElementFlagsByte(*descriptor) & 0x02u) != 0u) {
        if (descriptor->imagePlacementOverride == 0u) {
            cursor = ((cursor + 0x9fu) & 0xffffff80u) - 0x20u;
        }
        ::nfs::sweep53::LoadDescription_7ea9a0(Header(cursor), descriptor);
        previous = cursor;
        cursor += Measure_7e9bf0(descriptor);
    }
    if ((ElementFlagsByte(*descriptor) & 0x04u) != 0u) {
        if (descriptor->palettePlacementOverride == 0u) {
            cursor = ((cursor + 0x2fu) & 0xfffffff0u) - 0x20u;
            Link(previous, cursor);
        }
        Fill_7e9f70(Header(cursor), descriptor);
        previous = cursor;
        cursor += static_cast<unsigned>(SizeOf_7e9d50(descriptor));
    }
    if ((descriptor->flags & 0x100u) != 0u) {
        cursor = ((cursor + 0x2fu) & 0xfffffff0u) - 0x20u;
        Link(previous, cursor);
        Fill_7ea050(Header(cursor), descriptor);
        previous = cursor;
        cursor += 0x20u;
    }
    if ((ElementFlagsByte(*descriptor) & 0x10u) != 0u) {
        const unsigned element = ((cursor + 0x2fu) & 0xfffffff0u) - 0x20u;
        Link(previous, element);
        Fill_7ea130(Header(element), descriptor);
        previous = element;
        const unsigned rows = descriptor->hotSpotRows;
        const unsigned columns = descriptor->hotSpotColumns;
        cursor = element + rows * columns * 4u + 0x20u;
    }
    if ((ElementFlagsByte(*descriptor) & 0x80u) != 0u) {
        cursor = ((cursor + 0x1fu) & 0xfffffff0u) - 0x10u;
        Link(previous, cursor);
        Fill_7ea1f0(Header(cursor), descriptor);
        previous = cursor;
        cursor += descriptor->unk_84 + 0x10u;
    }
    if ((ElementFlagsByte(*descriptor) & 0x20u) != 0u) {
        const unsigned element = ((cursor + 0x1fu) & 0xfffffff0u) - 0x10u;
        Link(previous, element);
        auto* const origin = Header(element);
        ApplyFlags_7e9ef0(origin, descriptor);
        origin->kind = 0x6fu;
        const unsigned length = descriptor->originTextLength + 0x11u;
        if (element + 0x10u == 0u) {
            origin->payloadDistance = 0u;
            origin->payloadBytes = 0u;
        } else {
            origin->payloadDistance = 0x10u;
            origin->payloadBytes = length - 0x10u;
        }
        previous = element;
    }
    Link(previous, 0u);
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x007eabb0, nfs::egami::ShapeLayout::Write);
NFS_DIAGNOSTIC_CODE(0x007eabb0, nfs::egami::ShapeLayout::Write);
