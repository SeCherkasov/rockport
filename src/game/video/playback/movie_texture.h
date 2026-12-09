#pragma once
namespace nfs::render { struct TextureInfoPlatInterface; }
namespace nfs::video {
struct MovieTextureArguments;
struct MoviePlayer;
// Prepares published movie image/texture handles and copies frames into them.
// Image allocation remains delegated to the existing image provider.
class MovieTexture {
public:
    static __attribute__((always_inline)) inline render::TextureInfoPlatInterface& PlaybackRecord() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return playbackRecord_;
#else
        return *reinterpret_cast<render::TextureInfoPlatInterface*>(0x0091CB28u);
#endif
    }

    static void Fill(MoviePlayer* player, void* record, void* frame);
    static void __attribute__((naked, noipa)) BindFirstFrame(
        render::TextureInfoPlatInterface* texture, void* frame, unsigned unused);
private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static render::TextureInfoPlatInterface playbackRecord_;
#endif
    static void __attribute__((noipa, force_align_arg_pointer)) BindFirstFrameBorrowed(
        MovieTextureArguments& arguments);
    static void CreateImageForFrame(void* frame);
    static void BindImageTexture(render::TextureInfoPlatInterface* texture, void* image);
};
}
