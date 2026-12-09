#include "game/car/render/car_render_light_flares.h"
#include "game/file/archives/chunk_registration.h"
#include "game/memory/pools/fast_memory.h"
#include "core/hook.h"
#include <bit>
#include <cstdint>

namespace nfs::render {
namespace {

template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}

struct FlareClaims {
    int first = -1;
    int second = -1;

    bool Select(unsigned name, int row, unsigned& kind) {
        switch (name) {
        case 0x31a66786u: case 0xbf700a79u: case 0xa2a2fc7cu:
            kind = 1; return true;
        case 0x28cd78f5u: kind = 12; return true;
        case 0x1e4150b4u: kind = 5; return true;
        case 0x41489594u: kind = 10; return true;
        case 0x7a5bcf69u: case 0x9db90133u: case 0xd09091c6u:
            kind = 0; return true;
        case 0x6a52a241u: kind = 11; return true;
        case 0xb4348dbau: kind = 7; return true;
        case 0xe662c161u: kind = 6; return true;
        case 0x7a5b2f25u:
            if (first != row && first > 0) return false;
            first = row; kind = 3; return true;
        case 0x7adf7ef8u:
            if (second != row && second > 0) return false;
            second = row; kind = 3; return true;
        default: return false;
        }
    }
};

}  // namespace

void CarRenderLightFlares::Append(const CarFlareMarker* marker,
                                  unsigned name, unsigned kind) {
    auto* const owner = Held(this);
    marker = Held(marker);
    name = Held(name);
    kind = Held(kind);
    auto* const node = Held(static_cast<CarLightFlare*>(
        memory::FastMem::Global().Allocate(0x30u, nullptr)));
    node->name = name;
    node->kind = static_cast<unsigned char>(kind);
    node->group = kind == 5 || kind == 6 || kind == 7 || kind == 10 ||
                  kind == 11 || kind == 12 ? 2 : 4;
    // Payload words are read after Allocate, individually in native order.
    // They may contain arbitrary float bits and must never pass through x87.
    node->position[0] = marker->position[0];
    node->position[1] = marker->position[1];
    node->position[2] = marker->position[2];
    node->positionW = 0;
    node->direction[0] = marker->direction[0];
    node->direction[1] = marker->direction[1];
    node->direction[2] = marker->direction[2];
    auto* const head = &owner->effects;
    auto* const tail = head->previous;
    tail->next = &node->links;
    head->previous = &node->links;
    node->links.previous = tail;
    node->links.next = head;
}

unsigned CarRenderLightFlares::Create() {
    auto* const owner = Held(this);
    if (!owner->unk_88) return 0;
    FlareClaims claims;
    unsigned rowOffset = 0x177u;
    for (int row = 75; row >= 0; --row, rowOffset -= 5u) {
        const unsigned column = std::bit_cast<unsigned>(owner->firstModelColumn);
        auto* const slot = reinterpret_cast<volatile car::RenderInfoWord*>(
            reinterpret_cast<std::uintptr_t>(owner) + 0xb84u +
            (column + rowOffset) * 4u);
        auto* const model = Held(reinterpret_cast<void*>(
            static_cast<std::uintptr_t>(*slot & ~3u)));
        if (!model) continue;
        auto* marker = static_cast<CarFlareMarker*>(
            file::ChunkModelReference::NextRecord(model, nullptr));
        while (marker) {
            marker = Held(marker);
            const unsigned name = marker->name;
            unsigned kind;
            if (claims.Select(name, row, kind)) owner->Append(marker, name, kind);
            marker = static_cast<CarFlareMarker*>(
                file::ChunkModelReference::NextRecord(model, marker));
        }
    }
    return rowOffset;
}

unsigned NFS_THISCALL CreateCarRenderLightFlares(CarRenderLightFlares* self) {
    return self->Create();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x0074df10, nfs::render::CreateCarRenderLightFlares);
NFS_DIAGNOSTIC_CODE(0x0074df10, nfs::render::CreateCarRenderLightFlares);
