#include "game/frontend/widgets/heat_level_numeric.h"
#if defined(__i386__)
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "core/original.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
struct LegacyPublication final : HeatLevelPublication {
    void* Find(const char* package, unsigned key, unsigned kind) override {
        return kind ? FEPackage::FindCurrentObjectByHash(package, key, FEObjectKind::Image)
                    : FEPackage::FindCurrentObjectByHash(package, key);
    }
    void Texture(void* image, unsigned key) override { CodeAt<void(void*, unsigned)>(0x00515b90)(image, key); }
    void Script(void* image, unsigned key) override { FEObject::SelectScriptByHash(static_cast<FEObject*>(image), key, 1); }
};
}
HeatLevelPublication& LegacyHeatLevelPublication() { static LegacyPublication result; return result; }
const HeatLevelData& LegacyHeatLevelData() {
    static const HeatLevelData data{
        &NFS_OBJ(sharedUnitAndBaseInterface, .unity), &NFS_OBJ(earlySharedFloatFive),
        &NFS_OBJ(earlySharedFloat0p1), &NFS_OBJ(sharedFloat5eMinus4),
        reinterpret_cast<const char*>(NFS_AT(rdata_008B7328)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008B79EC))};
    return data;
}
} // namespace nfs::frontend
#endif
