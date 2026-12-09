#include "game/car/render/true_colour_skin.h"
#include "platform/render.h"
#include "platform/render/resources.h"
namespace nfs::car {
int ComposeTrueColourSkin(TrueColourSkin& skin, SkinMarkerTable& markers) {
    if (!skin.texture || skin.bitsPerPixel != 32) return 0;
    namespace gpu = platform::render;
    gpu::ImageMapping mapping{};
    if (gpu::MapTexture(skin.texture, 0, &mapping, gpu::MapAccess::Write) < 0) return 0;
    struct Unlock {
        TrueColourSkin& skin;
        ~Unlock() { gpu::UnlockTexture(skin.texture, 0); }
    } unlock{skin};
    RepaintSkinPixels(static_cast<unsigned*>(mapping.bits), int(skin.width) * skin.height,
                      skin.ground, skin.keys, skin.layers, skin.layerCount, markers);
    return 1;
}
}
