#pragma once

namespace nfs::attrib {

struct ChunkImage;

class AttributeExportLoader {
public:
    static void LoadDatabase(ChunkImage* image, const unsigned* key, const void* data);
    static void LoadClass(ChunkImage* image, const unsigned* key, const void* data);
    static void LoadCollection(ChunkImage* image, const unsigned* key,
                               const char* name, const void* data);
};

}  // namespace nfs::attrib
