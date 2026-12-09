#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/controllers/frontend_master_volume.h"
#include "game/audio/curves/gain_curve.h"
#include "game/audio/controllers/master_volume_sound_detail.h"
namespace nfs::audio {
namespace {
using namespace mastervolumedetail;
struct Attenuation {
    int raw;
    void* firstSettings;
    long double factor;
};
static_assert(offsetof(Attenuation, firstSettings) == 4);
static_assert(offsetof(Attenuation, factor) == 8);
// 4B5A18..5A35: the curve's three words remain pending through the owner
// reload and signed FILD. Spill only at the original extended precision.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SampleAttenuation(int input, Attenuation* frame) {
    asm volatile(
        "pushl $0\n\tpushl %%esi\n\tpushl $1\n\tcall %P[curve]\n\t"
        "movl %[owner],%%ecx\n\tmovl %%eax,(%%edi)\n\tfildl (%%edi)\n\t"
        "movl 0x24(%%ecx),%%eax\n\tmovl %%eax,4(%%edi)\n\taddl $12,%%esp\n\t"
        "fmuls %[scale]\n\tfstpt 8(%%edi)"
        : "+S"(input), "+D"(frame)
        : [curve] "i"(&SampleGainCurve),
          [owner] "m"(*reinterpret_cast<unsigned*>(NFS_AT_INT(bss_00911FA8))),
          [scale] "m"(NFS_OBJ(sharedSigned16NormalizationScale))
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
int Channel(void* settings, unsigned offset, long double attenuation) {
    const long double channel = Wide(Float(settings, offset));
    const long double master = Wide(Float(settings, 0));
    const long double product = channel * master * attenuation;
    return math::IntegerConversion::ToInt32(
        (Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - product) *
        NFS_OBJ(rdata_008969BC, .field_00));
}
}
void MasterVolumeSoundController::UpdateChannelLevels() {
    void* const settings = Settings();
    if (settings == nullptr) return;
    const int input = math::IntegerConversion::ToInt32(
        Wide(Float(settings, 0)) * NFS_OBJ(rdata_008969BC, .field_00));
    Attenuation attenuation;
    SampleAttenuation(input, &attenuation);
    const long double factor = attenuation.factor;
    // The first settings pointer is captured before the curve packet retires.
    Publish(this, 0x00, Channel(attenuation.firstSettings, 0x08, factor));
    Publish(this, 0x04, Channel(Settings(), 0x0c, factor));
    Publish(this, 0x08, Channel(Settings(), 0x04, factor));
    Publish(this, 0x0c, Channel(Settings(), 0x10, factor));
    Publish(this, 0x10, Channel(Settings(), 0x18, factor));
    Publish(this, 0x14, Channel(Settings(), 0x18, factor));
}
void MasterVolumeSoundController::UpdateFinalLevels() {
    Publish(this, 0x24, Word(reinterpret_cast<void*>(NFS_AT_INT(bss_009142B4))) == 3u ? 0x7fffu : 0u);
    const int level = math::IntegerConversion::ToInt32(
        Wide(Float(&FrontendMasterVolumeInput(), 0)) *
        NFS_OBJ(rdata_008969BC, .field_00));
    Publish(this, 0x28, level);
}
}  // namespace nfs::audio

#endif
