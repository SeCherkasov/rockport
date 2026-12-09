#include "game/runtime/processor_classification.h"
#include "game/runtime/processor_features.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {
void PublishClass(unsigned value) {
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00982910)) = value;
}
unsigned BrandClass(unsigned brand) {
    switch (brand) {
    case 0: return 0;
    case 1: case 2: case 3: case 4: case 6: case 7: return 2;
    case 8: case 9: case 10: case 11: case 14: return 3;
    default: return 5;
    }
}
} // namespace

void ProcessorClassification::ClassifyByBrand() {
    if (CpuId::ProbeLeavingIdToggled() == 0) return;
    // Leaf 1 has no ECX subleaf selector. The brand uses only EBX[3:0].
    PublishClass(BrandClass(CpuId::Query(1, 0).ebx & 0xfu));
}

void ProcessorClassification::ClassifyByFamily() {
    if (CpuId::ProbeLeavingIdToggled() == 0) return;
    const unsigned family = (CpuId::Query(1, 0).eax >> 8) & 0xfu;
    unsigned kind = 5;
    if (family == 4 || family == 5) kind = 0;
    else if (family == 6) kind = 4;
    PublishClass(kind);
}
} // namespace nfs::runtime

NFS_BIND_CODE(0x006d9850, nfs::runtime::ProcessorClassification::ClassifyByBrand);
NFS_DIAGNOSTIC_CODE(0x006d9850, nfs::runtime::ProcessorClassification::ClassifyByBrand);
NFS_BIND_CODE(0x006d9900, nfs::runtime::ProcessorClassification::ClassifyByFamily);
NFS_DIAGNOSTIC_CODE(0x006d9900, nfs::runtime::ProcessorClassification::ClassifyByFamily);
