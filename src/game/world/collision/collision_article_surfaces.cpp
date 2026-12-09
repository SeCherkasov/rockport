#include "game/world/collision/wcollisionarticle.h"

#include "core/hook.h"

// Accepted collection lookup; its allocation and surface algorithms are unchanged.
namespace nfs::attrib {
void* SurfaceLookup_6e95e0(const unsigned* key);
}

namespace nfs::world {
namespace {

using ArticleWord = unsigned __attribute__((may_alias));
using ArticleOffset = unsigned short __attribute__((may_alias));

}  // namespace

struct WCollisionArticle::SurfaceResolution {
    unsigned char* const article;

    bool AlreadyResolved() const {
        return *reinterpret_cast<volatile unsigned char*>(article + 8) != 0;
    }

    unsigned SurfaceCount() const {
        return *reinterpret_cast<volatile unsigned char*>(article + 9);
    }

    volatile ArticleWord* SurfaceRecord(unsigned index) const {
        // Both offsets are sampled afresh for each record, before its lookup.
        const unsigned surfaces =
            *reinterpret_cast<volatile ArticleOffset*>(article + 6);
        const unsigned header =
            *reinterpret_cast<volatile ArticleOffset*>(article + 2);
        return reinterpret_cast<volatile ArticleWord*>(
            article + surfaces + header + 0x10) + index;
    }

    void ResolveRecord(unsigned index) const {
        // The record address survives the callback. The provider receives a
        // private key home, rather than a reference to the in-place record.
        volatile ArticleWord* const record = SurfaceRecord(index);
        unsigned key = *record;
        void* const collection = attrib::SurfaceLookup_6e95e0(&key);
        *record = reinterpret_cast<unsigned>(collection);
    }

    void ResolveAll() const {
        if (AlreadyResolved()) {
            return;
        }

        unsigned count = SurfaceCount();
        unsigned index = 0;
        while (index < count) {
            ResolveRecord(index);
            // Native samples the next limit after publishing the collection;
            // offsets for the following record are not retained across lookup.
            count = SurfaceCount();
            ++index;
        }
        *reinterpret_cast<volatile unsigned char*>(article + 8) = 1;
    }
};

void NFS_THISCALL WCollisionArticle::ResolveSurfaces(void* self) {
    SurfaceResolution resolution{static_cast<unsigned char*>(self)};
    resolution.ResolveAll();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00763960, nfs::world::WCollisionArticle::ResolveSurfaces);
NFS_DIAGNOSTIC_CODE(0x00763960, nfs::world::WCollisionArticle::ResolveSurfaces);
