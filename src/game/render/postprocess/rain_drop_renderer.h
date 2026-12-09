#pragma once

namespace nfs::render {

class RainDropRenderer final {
public:
    static void Render(unsigned char direct);

private:
    struct Vertex;
    struct Drop;
    struct Workspace;

    static unsigned CopyScene(unsigned char direct);
    static void* Begin(unsigned source, Workspace& work);
    static void RenderDrops(void* effect, Workspace& work);
    static void PlaceDrop(void* effect, Workspace& work);
    static void BuildQuad(Workspace& work);
    static void Finish(void* effect);
};

}  // namespace nfs::render
