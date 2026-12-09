#include "game/render/textures/xbox360_texture_metadata.h"

#include <cstring>

namespace nfs::render {
bool BuildXboxTextureMetadata(const XboxTextureMetadataInput& input,
                             const void* source, XboxTextureRecordCopy& output) {
    if (!source) return false;
    std::memcpy(output.bytes.data(), source, output.bytes.size());
    auto& bytes = output.bytes;
    // Supplied STREAML2RA.BUN records in Region/Location2\\TempTextures.tpk.
    switch (input.requestedKey) {
    case 0x8cf113a8u: // ORG_CYPRESS_A_MM, source record 0x15c9db14.
    case 0x8cf1a009u: // ORG_CYPRESS_B_MM, source record 0x15c9db90.
        bytes[0x51] = 0;
        [[fallthrough]];
    case 0x512aa2d8u: // ORG_WIDETREE_A_MM, source record 0x15c9d924.
    case 0x9051ebcdu: // ORG_BRANCH_A_MM, source record 0x15c9dc0c.
        bytes[0x54] = 0;
        bytes[0x55] = 1;
        bytes[0x56] = 0;
        break;
    case 0xc3beec68u: // Source UPS XOR05 at 0x39e741b, record +0x4f.
        bytes[0x4f] = 2;
        break;
    }
    // Selection uses the original diffuse identity; a private replacement may
    // carry a different effect key while still supplying the draw's pixels.
    const unsigned effect = input.authoredEffectKey;
    // ASI 0x1002fcb0..0x1002fce9 writes the diffuse record, not ShaderBase.
    if (input.diffuse && (effect == 0xe128d5cfu || effect == 0x91d0d1dcu ||
                          effect == 0xee024fc6u)) {
        bytes[0x55] = 1;
        bytes[0x56] = 0;
        if (input.fixedTreeRenderOrder) {
            if (static_cast<signed char>(bytes[0x51]) < 3)
                bytes[0x51] = effect == 0x91d0d1dcu ? 3 : 4;
        } else {
            bytes[0x54] = 2;
        }
    }
    // The witnessed glass branch changes +0x54 on all five input textures.
    if (input.glass) bytes[0x54] = 2;
    return true;
}
} // namespace nfs::render
