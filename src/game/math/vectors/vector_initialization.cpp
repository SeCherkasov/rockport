#include "game/math/vectors/spanvector.h"

#include "core/field.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::math {
namespace {
unsigned FloatWord(const float& value) {
    unsigned word;
    __builtin_memcpy(&word, &value, sizeof word);
    return word;
}

// All three argument words are held before any destination store. Native
// 401180/46FC90 use integer moves, including for signalling-NaN payload bits.
float* PublishWords(float* result, unsigned x, unsigned y, unsigned z) {
    // Keep all incoming words in registers before any aliased destination store.
    asm volatile("" : "+r"(x), "+r"(y), "+r"(z) : : "memory");
    const unsigned words[3] = {x, y, z};
    StoreWord(result, 0, words[0]);
    StoreWord(result, 4, words[1]);
    StoreWord(result, 8, words[2]);
    return result;
}

#if defined(__i386__)
float* InitializeVector_00401180(float* result, unsigned x, unsigned y, unsigned z)
    __attribute__((no_icf, force_align_arg_pointer));
float* InitializeVector_00401180(float* result, unsigned x, unsigned y, unsigned z) {
    return PublishWords(result, x, y, z);
}
float* InitializeVector_0046fc90(float* result, unsigned x, unsigned y, unsigned z)
    __attribute__((no_icf, force_align_arg_pointer));
float* InitializeVector_0046fc90(float* result, unsigned x, unsigned y, unsigned z) {
    return PublishWords(result, x, y, z);
}
#endif
}  // namespace

// The array callback ignores the reply, but the native constructor returns
// its storage in EAX. No component or padding is initialized.
#if defined(__i386__)
__attribute__((naked, noipa)) void NFS_THISCALL DefaultConstructVector3Element(void*) {
    asm volatile("movl %%ecx, %%eax\n\tret" ::: "eax");
}
#else
void DefaultConstructVector3Element(void*) {}
#endif

float* Initialize3(float* result, float x, float y, float z) {
    return PublishWords(result, FloatWord(x), FloatWord(y), FloatWord(z));
}
float* Initialize3FirstWord(float* result, unsigned xWord, float y, float z) {
    return PublishWords(result, xWord, FloatWord(y), FloatWord(z));
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x00401180, nfs::math::InitializeVector_00401180);
NFS_DIAGNOSTIC_CODE(0x00401180, nfs::math::InitializeVector_00401180);
NFS_BIND_CODE(0x0046fc90, nfs::math::InitializeVector_0046fc90);
NFS_DIAGNOSTIC_CODE(0x0046fc90, nfs::math::InitializeVector_0046fc90);

NFS_BIND_CODE(0x00402190, nfs::math::DefaultConstructVector3Element);
NFS_DIAGNOSTIC_CODE(0x00402190, nfs::math::DefaultConstructVector3Element);

#endif
