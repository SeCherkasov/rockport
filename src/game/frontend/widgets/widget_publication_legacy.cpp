#include "game/frontend/widgets/widget_publication.h"
#if defined(__i386__)
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/festring.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementExtent_515520(void*, float*, float*);
void ElementOrigin_514fd0(void*, float*, float*);
void SetPair38_5155e0(void*, unsigned, unsigned);
void PublishField_515c00(void*, unsigned);

namespace {
struct LegacyPublication final : WidgetPublication {
    void Extent(void* element, float* x, float* y) override {
        ElementExtent_515520(element, x, y);
    }
    void Origin(void* element, float* x, float* y) override {
        ElementOrigin_514fd0(element, x, y);
    }
    void SetExtent(void* element, unsigned x, unsigned y) override {
        SetPair38_5155e0(element, x, y);
    }
    void Place(void* element, unsigned x, unsigned y) override {
        CodeAt<void(void*, unsigned, unsigned)>(0x00524cc0)(element, x, y);
    }
    void ReadScale(void* element, float* x, float* y) override {
        FEObject::ReadSurfaceScale(static_cast<FEObject*>(element), x, y);
    }
    void WriteScale(void* element, unsigned x, unsigned y) override {
        FEObject::WriteSurfaceScale(static_cast<FEObject*>(element), x, y);
    }
    void Integer(void* element, int value) override {
        FEString::Format(element,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), value);
    }
    void Number(void* element, double value) override {
        FEString::Format(element,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A0C24)), value);
    }
    void Caption(void* element, unsigned key) override {
        PublishField_515c00(element, key);
    }
    void Script(void* element, unsigned key) override {
        FEObject::SelectScriptByHash(static_cast<FEObject*>(element), key, 1);
    }
};
} // namespace

WidgetPublication& LegacyWidgetPublication() {
    static LegacyPublication result;
    return result;
}
} // namespace nfs::frontend
#endif
