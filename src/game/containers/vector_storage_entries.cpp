#include "game/containers/vector_storage.h"
#include "game/containers/word_vector.h"
#include "game/containers/word_range.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {
namespace {
unsigned __attribute__((noipa, force_align_arg_pointer))
PushWordNative(Vector* receiver, const unsigned* value,
               volatile unsigned* receiverHome) {
    volatile Vector* const self = receiver;
    unsigned* const first = self->first;
    if (first != nullptr &&
        static_cast<unsigned>(containers::WordDistance(self->last, first)) <
        static_cast<unsigned>(containers::WordDistance(self->end, first))) {
        unsigned* const destination = self->last;
        // 5f3b0f changes only the low byte of the saved incoming ECX.
        *reinterpret_cast<volatile unsigned char*>(receiverHome) = 0;
        const unsigned result = reinterpret_cast<unsigned>(
            containers::FillWords(destination, 1, value));
        self->last = reinterpret_cast<unsigned*>(
            reinterpret_cast<unsigned>(destination) + 4u);
        return result;
    }
    return receiver->InsertWords(self->last, 1, value);
}
}  // namespace

unsigned NFS_THISCALL __attribute__((naked, noipa))
VectorInsertWords(Vector*, unsigned*, unsigned, const unsigned*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12\n\t"
        :: [body] "i"(&Vector::InsertWordsIncoming) : "memory");
}
unsigned NFS_THISCALL __attribute__((naked, noipa))
VectorPushWord(Vector*, const unsigned*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%esp,%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $4\n\t"
        :: [body] "i"(&PushWordNative) : "memory");
}
namespace {
inline const char* const kStlTag = "STL";
unsigned char* Byte(void* self, unsigned offset) {
    return static_cast<unsigned char*>(self) + offset;
}
}  // namespace

void NFS_THISCALL VectorFree_45b040(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, kStlTag);
}

void NFS_THISCALL VectorFree_4c6810(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4c6860(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4c9060(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4c90d0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4c9110(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4c9150(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4c9530(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, kStlTag);
}

void NFS_THISCALL VectorFree_4c9570(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4ca260(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4ca2a0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4cb5f0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, kStlTag);
}

void NFS_THISCALL VectorFree_4cb6d0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4cb710(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4cbc50(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4cbc90(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4cc580(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4f2480(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4f4620(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4f4c10(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4f4c50(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_508400(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_5092c0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_509480(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_59c480(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, kStlTag);
}

void NFS_THISCALL VectorFree_5ea640(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ea750(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ea7f0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ec300(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ec370(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ec500(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ec570(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ec630(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ec750(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ec790(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ec820(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ed600(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ed640(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x7c))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ed920(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ee3b0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ee3f0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ee480(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ee4c0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ee500(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x08))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ee720(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x14))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5ee8e0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_5eefe0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_60ff10(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_60ffc0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_612b30(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_612c30(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_612cd0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_612f90(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_613020(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_613460(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_6134a0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_613530(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x08))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_613660(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x14))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_613730(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_67db90(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_680110(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_680b50(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_681300(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_6813d0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x10))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_6e2820(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, kStlTag);
}

void NFS_THISCALL VectorFree_6e29f0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, kStlTag);
}

void NFS_THISCALL VectorFree_6f3b50(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_6f3ba0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_6f60b0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_6f6120(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_6f6160(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_6f6710(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(4, nullptr);
}

void NFS_THISCALL VectorFree_6f6e70(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_6f6f60(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_6f79d0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(4, nullptr);
}

void NFS_THISCALL VectorFree_708880(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_7088d0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_708970(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_7089c0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_708cd0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_708d20(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70adc0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70ae40(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70ae90(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70af70(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70b020(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70b070(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70b0e0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70b380(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70b3c0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70b400(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70b440(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70b4f0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_70c300(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70c4e0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70cd90(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70d710(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70d9e0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70da20(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70dc80(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_70dcc0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_70e3d0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_70e410(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_70ea30(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_754720(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_754780(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_758790(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_7587d0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_758810(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_758850(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_758ed0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_75a8a0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_779c60(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_779cb0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_779d00(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77c310(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77c350(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77c390(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77c3d0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77c410(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77c450(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77cc00(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77cc50(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77cc90(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77d250(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77d290(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_77d400(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_4301b0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(5, kStlTag);
}

void NFS_THISCALL VectorFree_432b40(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(5, kStlTag);
}

void NFS_THISCALL VectorFree_424bb0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_424c40(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_424d50(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_424da0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_424e30(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_424ea0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42ca70(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42cbb0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42ccf0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42cd30(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42cda0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42cdf0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42cf60(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_42cfd0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_42d010(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42ebb0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42f870(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42f8b0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42f8f0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42f930(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42f970(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42fc70(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_42fcb0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_42fd90(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_42fdd0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_42fe10(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_430780(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_4326b0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_4327e0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(2, nullptr);
}

void NFS_THISCALL VectorFree_432b80(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(5, nullptr);
}

void NFS_THISCALL VectorFree_432e50(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(3, nullptr);
}

void NFS_THISCALL VectorFree_433cf0(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(5, nullptr);
}

void NFS_THISCALL VectorFree_433d30(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(5, nullptr);
}

void NFS_THISCALL VectorFree_435450(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(5, nullptr);
}

void NFS_THISCALL VectorFree_435490(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x14))->Release(5, nullptr);
}

void NFS_THISCALL VectorFree_438150(void* self) {
    reinterpret_cast<containers::VectorStorage*>(Byte(self, 0x04))->Release(5, nullptr);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005f0f00, nfs::stl::VectorInsertWords);
NFS_DIAGNOSTIC_CODE(0x005f0f00, nfs::stl::VectorInsertWords);
NFS_BIND_CODE(0x005f3ae0, nfs::stl::VectorPushWord);
NFS_DIAGNOSTIC_CODE(0x005f3ae0, nfs::stl::VectorPushWord);
NFS_BIND_CODE(0x005f54b0, nfs::stl::VectorPushWord);
NFS_DIAGNOSTIC_CODE(0x005f54b0, nfs::stl::VectorPushWord);

NFS_BIND_CODE(0x0045b040, nfs::stl::VectorFree_45b040);
NFS_DIAGNOSTIC_CODE(0x0045b040, nfs::stl::VectorFree_45b040);
NFS_BIND_CODE(0x004c6810, nfs::stl::VectorFree_4c6810);
NFS_DIAGNOSTIC_CODE(0x004c6810, nfs::stl::VectorFree_4c6810);
NFS_BIND_CODE(0x004c6860, nfs::stl::VectorFree_4c6860);
NFS_DIAGNOSTIC_CODE(0x004c6860, nfs::stl::VectorFree_4c6860);
NFS_BIND_CODE(0x004c9060, nfs::stl::VectorFree_4c9060);
NFS_DIAGNOSTIC_CODE(0x004c9060, nfs::stl::VectorFree_4c9060);
NFS_BIND_CODE(0x004c90d0, nfs::stl::VectorFree_4c90d0);
NFS_DIAGNOSTIC_CODE(0x004c90d0, nfs::stl::VectorFree_4c90d0);
NFS_BIND_CODE(0x004c9110, nfs::stl::VectorFree_4c9110);
NFS_DIAGNOSTIC_CODE(0x004c9110, nfs::stl::VectorFree_4c9110);
NFS_BIND_CODE(0x004c9150, nfs::stl::VectorFree_4c9150);
NFS_DIAGNOSTIC_CODE(0x004c9150, nfs::stl::VectorFree_4c9150);
NFS_BIND_CODE(0x004c9530, nfs::stl::VectorFree_4c9530);
NFS_DIAGNOSTIC_CODE(0x004c9530, nfs::stl::VectorFree_4c9530);
NFS_BIND_CODE(0x004c9570, nfs::stl::VectorFree_4c9570);
NFS_DIAGNOSTIC_CODE(0x004c9570, nfs::stl::VectorFree_4c9570);
NFS_BIND_CODE(0x004ca260, nfs::stl::VectorFree_4ca260);
NFS_DIAGNOSTIC_CODE(0x004ca260, nfs::stl::VectorFree_4ca260);
NFS_BIND_CODE(0x004ca2a0, nfs::stl::VectorFree_4ca2a0);
NFS_DIAGNOSTIC_CODE(0x004ca2a0, nfs::stl::VectorFree_4ca2a0);
NFS_BIND_CODE(0x004cb5f0, nfs::stl::VectorFree_4cb5f0);
NFS_DIAGNOSTIC_CODE(0x004cb5f0, nfs::stl::VectorFree_4cb5f0);
NFS_BIND_CODE(0x004cb6d0, nfs::stl::VectorFree_4cb6d0);
NFS_DIAGNOSTIC_CODE(0x004cb6d0, nfs::stl::VectorFree_4cb6d0);
NFS_BIND_CODE(0x004cb710, nfs::stl::VectorFree_4cb710);
NFS_DIAGNOSTIC_CODE(0x004cb710, nfs::stl::VectorFree_4cb710);
NFS_BIND_CODE(0x004cbc50, nfs::stl::VectorFree_4cbc50);
NFS_DIAGNOSTIC_CODE(0x004cbc50, nfs::stl::VectorFree_4cbc50);
NFS_BIND_CODE(0x004cbc90, nfs::stl::VectorFree_4cbc90);
NFS_DIAGNOSTIC_CODE(0x004cbc90, nfs::stl::VectorFree_4cbc90);
NFS_BIND_CODE(0x004cc580, nfs::stl::VectorFree_4cc580);
NFS_DIAGNOSTIC_CODE(0x004cc580, nfs::stl::VectorFree_4cc580);
NFS_BIND_CODE(0x004f2480, nfs::stl::VectorFree_4f2480);
NFS_DIAGNOSTIC_CODE(0x004f2480, nfs::stl::VectorFree_4f2480);
NFS_BIND_CODE(0x004f4620, nfs::stl::VectorFree_4f4620);
NFS_DIAGNOSTIC_CODE(0x004f4620, nfs::stl::VectorFree_4f4620);
NFS_BIND_CODE(0x004f4c10, nfs::stl::VectorFree_4f4c10);
NFS_DIAGNOSTIC_CODE(0x004f4c10, nfs::stl::VectorFree_4f4c10);
NFS_BIND_CODE(0x004f4c50, nfs::stl::VectorFree_4f4c50);
NFS_DIAGNOSTIC_CODE(0x004f4c50, nfs::stl::VectorFree_4f4c50);
NFS_BIND_CODE(0x00508400, nfs::stl::VectorFree_508400);
NFS_DIAGNOSTIC_CODE(0x00508400, nfs::stl::VectorFree_508400);
NFS_BIND_CODE(0x005092c0, nfs::stl::VectorFree_5092c0);
NFS_DIAGNOSTIC_CODE(0x005092c0, nfs::stl::VectorFree_5092c0);
NFS_BIND_CODE(0x00509480, nfs::stl::VectorFree_509480);
NFS_DIAGNOSTIC_CODE(0x00509480, nfs::stl::VectorFree_509480);
NFS_BIND_CODE(0x0059c480, nfs::stl::VectorFree_59c480);
NFS_DIAGNOSTIC_CODE(0x0059c480, nfs::stl::VectorFree_59c480);
NFS_BIND_CODE(0x005ea640, nfs::stl::VectorFree_5ea640);
NFS_DIAGNOSTIC_CODE(0x005ea640, nfs::stl::VectorFree_5ea640);
NFS_BIND_CODE(0x005ea750, nfs::stl::VectorFree_5ea750);
NFS_DIAGNOSTIC_CODE(0x005ea750, nfs::stl::VectorFree_5ea750);
NFS_BIND_CODE(0x005ea7f0, nfs::stl::VectorFree_5ea7f0);
NFS_DIAGNOSTIC_CODE(0x005ea7f0, nfs::stl::VectorFree_5ea7f0);
NFS_BIND_CODE(0x005ec300, nfs::stl::VectorFree_5ec300);
NFS_DIAGNOSTIC_CODE(0x005ec300, nfs::stl::VectorFree_5ec300);
NFS_BIND_CODE(0x005ec370, nfs::stl::VectorFree_5ec370);
NFS_DIAGNOSTIC_CODE(0x005ec370, nfs::stl::VectorFree_5ec370);
NFS_BIND_CODE(0x005ec500, nfs::stl::VectorFree_5ec500);
NFS_DIAGNOSTIC_CODE(0x005ec500, nfs::stl::VectorFree_5ec500);
NFS_BIND_CODE(0x005ec570, nfs::stl::VectorFree_5ec570);
NFS_DIAGNOSTIC_CODE(0x005ec570, nfs::stl::VectorFree_5ec570);
NFS_BIND_CODE(0x005ec630, nfs::stl::VectorFree_5ec630);
NFS_DIAGNOSTIC_CODE(0x005ec630, nfs::stl::VectorFree_5ec630);
NFS_BIND_CODE(0x005ec750, nfs::stl::VectorFree_5ec750);
NFS_DIAGNOSTIC_CODE(0x005ec750, nfs::stl::VectorFree_5ec750);
NFS_BIND_CODE(0x005ec790, nfs::stl::VectorFree_5ec790);
NFS_DIAGNOSTIC_CODE(0x005ec790, nfs::stl::VectorFree_5ec790);
NFS_BIND_CODE(0x005ec820, nfs::stl::VectorFree_5ec820);
NFS_DIAGNOSTIC_CODE(0x005ec820, nfs::stl::VectorFree_5ec820);
NFS_BIND_CODE(0x005ed600, nfs::stl::VectorFree_5ed600);
NFS_DIAGNOSTIC_CODE(0x005ed600, nfs::stl::VectorFree_5ed600);
NFS_BIND_CODE(0x005ed640, nfs::stl::VectorFree_5ed640);
NFS_DIAGNOSTIC_CODE(0x005ed640, nfs::stl::VectorFree_5ed640);
NFS_BIND_CODE(0x005ed920, nfs::stl::VectorFree_5ed920);
NFS_DIAGNOSTIC_CODE(0x005ed920, nfs::stl::VectorFree_5ed920);
NFS_BIND_CODE(0x005ee3b0, nfs::stl::VectorFree_5ee3b0);
NFS_DIAGNOSTIC_CODE(0x005ee3b0, nfs::stl::VectorFree_5ee3b0);
NFS_BIND_CODE(0x005ee3f0, nfs::stl::VectorFree_5ee3f0);
NFS_DIAGNOSTIC_CODE(0x005ee3f0, nfs::stl::VectorFree_5ee3f0);
NFS_BIND_CODE(0x005ee480, nfs::stl::VectorFree_5ee480);
NFS_DIAGNOSTIC_CODE(0x005ee480, nfs::stl::VectorFree_5ee480);
NFS_BIND_CODE(0x005ee4c0, nfs::stl::VectorFree_5ee4c0);
NFS_DIAGNOSTIC_CODE(0x005ee4c0, nfs::stl::VectorFree_5ee4c0);
NFS_BIND_CODE(0x005ee500, nfs::stl::VectorFree_5ee500);
NFS_DIAGNOSTIC_CODE(0x005ee500, nfs::stl::VectorFree_5ee500);
NFS_BIND_CODE(0x005ee720, nfs::stl::VectorFree_5ee720);
NFS_DIAGNOSTIC_CODE(0x005ee720, nfs::stl::VectorFree_5ee720);
NFS_BIND_CODE(0x005ee8e0, nfs::stl::VectorFree_5ee8e0);
NFS_DIAGNOSTIC_CODE(0x005ee8e0, nfs::stl::VectorFree_5ee8e0);
NFS_BIND_CODE(0x005eefe0, nfs::stl::VectorFree_5eefe0);
NFS_DIAGNOSTIC_CODE(0x005eefe0, nfs::stl::VectorFree_5eefe0);
NFS_BIND_CODE(0x0060ff10, nfs::stl::VectorFree_60ff10);
NFS_DIAGNOSTIC_CODE(0x0060ff10, nfs::stl::VectorFree_60ff10);
NFS_BIND_CODE(0x0060ffc0, nfs::stl::VectorFree_60ffc0);
NFS_DIAGNOSTIC_CODE(0x0060ffc0, nfs::stl::VectorFree_60ffc0);
NFS_BIND_CODE(0x00612b30, nfs::stl::VectorFree_612b30);
NFS_DIAGNOSTIC_CODE(0x00612b30, nfs::stl::VectorFree_612b30);
NFS_BIND_CODE(0x00612c30, nfs::stl::VectorFree_612c30);
NFS_DIAGNOSTIC_CODE(0x00612c30, nfs::stl::VectorFree_612c30);
NFS_BIND_CODE(0x00612cd0, nfs::stl::VectorFree_612cd0);
NFS_DIAGNOSTIC_CODE(0x00612cd0, nfs::stl::VectorFree_612cd0);
NFS_BIND_CODE(0x00612f90, nfs::stl::VectorFree_612f90);
NFS_DIAGNOSTIC_CODE(0x00612f90, nfs::stl::VectorFree_612f90);
NFS_BIND_CODE(0x00613020, nfs::stl::VectorFree_613020);
NFS_DIAGNOSTIC_CODE(0x00613020, nfs::stl::VectorFree_613020);
NFS_BIND_CODE(0x00613460, nfs::stl::VectorFree_613460);
NFS_DIAGNOSTIC_CODE(0x00613460, nfs::stl::VectorFree_613460);
NFS_BIND_CODE(0x006134a0, nfs::stl::VectorFree_6134a0);
NFS_DIAGNOSTIC_CODE(0x006134a0, nfs::stl::VectorFree_6134a0);
NFS_BIND_CODE(0x00613530, nfs::stl::VectorFree_613530);
NFS_DIAGNOSTIC_CODE(0x00613530, nfs::stl::VectorFree_613530);
NFS_BIND_CODE(0x00613660, nfs::stl::VectorFree_613660);
NFS_DIAGNOSTIC_CODE(0x00613660, nfs::stl::VectorFree_613660);
NFS_BIND_CODE(0x00613730, nfs::stl::VectorFree_613730);
NFS_DIAGNOSTIC_CODE(0x00613730, nfs::stl::VectorFree_613730);
NFS_BIND_CODE(0x0067db90, nfs::stl::VectorFree_67db90);
NFS_DIAGNOSTIC_CODE(0x0067db90, nfs::stl::VectorFree_67db90);
NFS_BIND_CODE(0x00680110, nfs::stl::VectorFree_680110);
NFS_DIAGNOSTIC_CODE(0x00680110, nfs::stl::VectorFree_680110);
NFS_BIND_CODE(0x00680b50, nfs::stl::VectorFree_680b50);
NFS_DIAGNOSTIC_CODE(0x00680b50, nfs::stl::VectorFree_680b50);
NFS_BIND_CODE(0x00681300, nfs::stl::VectorFree_681300);
NFS_DIAGNOSTIC_CODE(0x00681300, nfs::stl::VectorFree_681300);
NFS_BIND_CODE(0x006813d0, nfs::stl::VectorFree_6813d0);
NFS_DIAGNOSTIC_CODE(0x006813d0, nfs::stl::VectorFree_6813d0);
NFS_BIND_CODE(0x006e2820, nfs::stl::VectorFree_6e2820);
NFS_DIAGNOSTIC_CODE(0x006e2820, nfs::stl::VectorFree_6e2820);
NFS_BIND_CODE(0x006e29f0, nfs::stl::VectorFree_6e29f0);
NFS_DIAGNOSTIC_CODE(0x006e29f0, nfs::stl::VectorFree_6e29f0);
NFS_BIND_CODE(0x006f3b50, nfs::stl::VectorFree_6f3b50);
NFS_DIAGNOSTIC_CODE(0x006f3b50, nfs::stl::VectorFree_6f3b50);
NFS_BIND_CODE(0x006f3ba0, nfs::stl::VectorFree_6f3ba0);
NFS_DIAGNOSTIC_CODE(0x006f3ba0, nfs::stl::VectorFree_6f3ba0);
NFS_BIND_CODE(0x006f60b0, nfs::stl::VectorFree_6f60b0);
NFS_DIAGNOSTIC_CODE(0x006f60b0, nfs::stl::VectorFree_6f60b0);
NFS_BIND_CODE(0x006f6120, nfs::stl::VectorFree_6f6120);
NFS_DIAGNOSTIC_CODE(0x006f6120, nfs::stl::VectorFree_6f6120);
NFS_BIND_CODE(0x006f6160, nfs::stl::VectorFree_6f6160);
NFS_DIAGNOSTIC_CODE(0x006f6160, nfs::stl::VectorFree_6f6160);
NFS_BIND_CODE(0x006f6710, nfs::stl::VectorFree_6f6710);
NFS_DIAGNOSTIC_CODE(0x006f6710, nfs::stl::VectorFree_6f6710);
NFS_BIND_CODE(0x006f80f0, nfs::stl::VectorFree_6f6710);
NFS_DIAGNOSTIC_CODE(0x006f80f0, nfs::stl::VectorFree_6f6710);
NFS_BIND_CODE(0x006f6e70, nfs::stl::VectorFree_6f6e70);
NFS_DIAGNOSTIC_CODE(0x006f6e70, nfs::stl::VectorFree_6f6e70);
NFS_BIND_CODE(0x006f6f60, nfs::stl::VectorFree_6f6f60);
NFS_DIAGNOSTIC_CODE(0x006f6f60, nfs::stl::VectorFree_6f6f60);
NFS_BIND_CODE(0x006f79d0, nfs::stl::VectorFree_6f79d0);
NFS_DIAGNOSTIC_CODE(0x006f79d0, nfs::stl::VectorFree_6f79d0);
NFS_BIND_CODE(0x00708880, nfs::stl::VectorFree_708880);
NFS_DIAGNOSTIC_CODE(0x00708880, nfs::stl::VectorFree_708880);
NFS_BIND_CODE(0x007088d0, nfs::stl::VectorFree_7088d0);
NFS_DIAGNOSTIC_CODE(0x007088d0, nfs::stl::VectorFree_7088d0);
NFS_BIND_CODE(0x00708970, nfs::stl::VectorFree_708970);
NFS_DIAGNOSTIC_CODE(0x00708970, nfs::stl::VectorFree_708970);
NFS_BIND_CODE(0x007089c0, nfs::stl::VectorFree_7089c0);
NFS_DIAGNOSTIC_CODE(0x007089c0, nfs::stl::VectorFree_7089c0);
NFS_BIND_CODE(0x00708cd0, nfs::stl::VectorFree_708cd0);
NFS_DIAGNOSTIC_CODE(0x00708cd0, nfs::stl::VectorFree_708cd0);
NFS_BIND_CODE(0x00708d20, nfs::stl::VectorFree_708d20);
NFS_DIAGNOSTIC_CODE(0x00708d20, nfs::stl::VectorFree_708d20);
NFS_BIND_CODE(0x0070adc0, nfs::stl::VectorFree_70adc0);
NFS_DIAGNOSTIC_CODE(0x0070adc0, nfs::stl::VectorFree_70adc0);
NFS_BIND_CODE(0x0070ae40, nfs::stl::VectorFree_70ae40);
NFS_DIAGNOSTIC_CODE(0x0070ae40, nfs::stl::VectorFree_70ae40);
NFS_BIND_CODE(0x0070ae90, nfs::stl::VectorFree_70ae90);
NFS_DIAGNOSTIC_CODE(0x0070ae90, nfs::stl::VectorFree_70ae90);
NFS_BIND_CODE(0x0070af70, nfs::stl::VectorFree_70af70);
NFS_DIAGNOSTIC_CODE(0x0070af70, nfs::stl::VectorFree_70af70);
NFS_BIND_CODE(0x0070b020, nfs::stl::VectorFree_70b020);
NFS_DIAGNOSTIC_CODE(0x0070b020, nfs::stl::VectorFree_70b020);
NFS_BIND_CODE(0x0070b070, nfs::stl::VectorFree_70b070);
NFS_DIAGNOSTIC_CODE(0x0070b070, nfs::stl::VectorFree_70b070);
NFS_BIND_CODE(0x0070b0e0, nfs::stl::VectorFree_70b0e0);
NFS_DIAGNOSTIC_CODE(0x0070b0e0, nfs::stl::VectorFree_70b0e0);
NFS_BIND_CODE(0x0070b380, nfs::stl::VectorFree_70b380);
NFS_DIAGNOSTIC_CODE(0x0070b380, nfs::stl::VectorFree_70b380);
NFS_BIND_CODE(0x0070b3c0, nfs::stl::VectorFree_70b3c0);
NFS_DIAGNOSTIC_CODE(0x0070b3c0, nfs::stl::VectorFree_70b3c0);
NFS_BIND_CODE(0x0070b400, nfs::stl::VectorFree_70b400);
NFS_DIAGNOSTIC_CODE(0x0070b400, nfs::stl::VectorFree_70b400);
NFS_BIND_CODE(0x0070b440, nfs::stl::VectorFree_70b440);
NFS_DIAGNOSTIC_CODE(0x0070b440, nfs::stl::VectorFree_70b440);
NFS_BIND_CODE(0x0070b4f0, nfs::stl::VectorFree_70b4f0);
NFS_DIAGNOSTIC_CODE(0x0070b4f0, nfs::stl::VectorFree_70b4f0);
NFS_BIND_CODE(0x0070c300, nfs::stl::VectorFree_70c300);
NFS_DIAGNOSTIC_CODE(0x0070c300, nfs::stl::VectorFree_70c300);
NFS_BIND_CODE(0x0070c4e0, nfs::stl::VectorFree_70c4e0);
NFS_DIAGNOSTIC_CODE(0x0070c4e0, nfs::stl::VectorFree_70c4e0);
NFS_BIND_CODE(0x0070cd90, nfs::stl::VectorFree_70cd90);
NFS_DIAGNOSTIC_CODE(0x0070cd90, nfs::stl::VectorFree_70cd90);
NFS_BIND_CODE(0x0070d710, nfs::stl::VectorFree_70d710);
NFS_DIAGNOSTIC_CODE(0x0070d710, nfs::stl::VectorFree_70d710);
NFS_BIND_CODE(0x0070d9e0, nfs::stl::VectorFree_70d9e0);
NFS_DIAGNOSTIC_CODE(0x0070d9e0, nfs::stl::VectorFree_70d9e0);
NFS_BIND_CODE(0x0070da20, nfs::stl::VectorFree_70da20);
NFS_DIAGNOSTIC_CODE(0x0070da20, nfs::stl::VectorFree_70da20);
NFS_BIND_CODE(0x0070dc80, nfs::stl::VectorFree_70dc80);
NFS_DIAGNOSTIC_CODE(0x0070dc80, nfs::stl::VectorFree_70dc80);
NFS_BIND_CODE(0x0070dcc0, nfs::stl::VectorFree_70dcc0);
NFS_DIAGNOSTIC_CODE(0x0070dcc0, nfs::stl::VectorFree_70dcc0);
NFS_BIND_CODE(0x0070e3d0, nfs::stl::VectorFree_70e3d0);
NFS_DIAGNOSTIC_CODE(0x0070e3d0, nfs::stl::VectorFree_70e3d0);
NFS_BIND_CODE(0x0070e410, nfs::stl::VectorFree_70e410);
NFS_DIAGNOSTIC_CODE(0x0070e410, nfs::stl::VectorFree_70e410);
NFS_BIND_CODE(0x0070ea30, nfs::stl::VectorFree_70ea30);
NFS_DIAGNOSTIC_CODE(0x0070ea30, nfs::stl::VectorFree_70ea30);
NFS_BIND_CODE(0x00754720, nfs::stl::VectorFree_754720);
NFS_DIAGNOSTIC_CODE(0x00754720, nfs::stl::VectorFree_754720);
NFS_BIND_CODE(0x00754780, nfs::stl::VectorFree_754780);
NFS_DIAGNOSTIC_CODE(0x00754780, nfs::stl::VectorFree_754780);
NFS_BIND_CODE(0x00758790, nfs::stl::VectorFree_758790);
NFS_DIAGNOSTIC_CODE(0x00758790, nfs::stl::VectorFree_758790);
NFS_BIND_CODE(0x007587d0, nfs::stl::VectorFree_7587d0);
NFS_DIAGNOSTIC_CODE(0x007587d0, nfs::stl::VectorFree_7587d0);
NFS_BIND_CODE(0x00758810, nfs::stl::VectorFree_758810);
NFS_DIAGNOSTIC_CODE(0x00758810, nfs::stl::VectorFree_758810);
NFS_BIND_CODE(0x00758850, nfs::stl::VectorFree_758850);
NFS_DIAGNOSTIC_CODE(0x00758850, nfs::stl::VectorFree_758850);
NFS_BIND_CODE(0x00758ed0, nfs::stl::VectorFree_758ed0);
NFS_DIAGNOSTIC_CODE(0x00758ed0, nfs::stl::VectorFree_758ed0);
NFS_BIND_CODE(0x0075a8a0, nfs::stl::VectorFree_75a8a0);
NFS_DIAGNOSTIC_CODE(0x0075a8a0, nfs::stl::VectorFree_75a8a0);
NFS_BIND_CODE(0x00779c60, nfs::stl::VectorFree_779c60);
NFS_DIAGNOSTIC_CODE(0x00779c60, nfs::stl::VectorFree_779c60);
NFS_BIND_CODE(0x00779cb0, nfs::stl::VectorFree_779cb0);
NFS_DIAGNOSTIC_CODE(0x00779cb0, nfs::stl::VectorFree_779cb0);
NFS_BIND_CODE(0x00779d00, nfs::stl::VectorFree_779d00);
NFS_DIAGNOSTIC_CODE(0x00779d00, nfs::stl::VectorFree_779d00);
NFS_BIND_CODE(0x0077c310, nfs::stl::VectorFree_77c310);
NFS_DIAGNOSTIC_CODE(0x0077c310, nfs::stl::VectorFree_77c310);
NFS_BIND_CODE(0x0077c350, nfs::stl::VectorFree_77c350);
NFS_DIAGNOSTIC_CODE(0x0077c350, nfs::stl::VectorFree_77c350);
NFS_BIND_CODE(0x0077c390, nfs::stl::VectorFree_77c390);
NFS_DIAGNOSTIC_CODE(0x0077c390, nfs::stl::VectorFree_77c390);
NFS_BIND_CODE(0x0077c3d0, nfs::stl::VectorFree_77c3d0);
NFS_DIAGNOSTIC_CODE(0x0077c3d0, nfs::stl::VectorFree_77c3d0);
NFS_BIND_CODE(0x0077c410, nfs::stl::VectorFree_77c410);
NFS_DIAGNOSTIC_CODE(0x0077c410, nfs::stl::VectorFree_77c410);
NFS_BIND_CODE(0x0077c450, nfs::stl::VectorFree_77c450);
NFS_DIAGNOSTIC_CODE(0x0077c450, nfs::stl::VectorFree_77c450);
NFS_BIND_CODE(0x0077cc00, nfs::stl::VectorFree_77cc00);
NFS_DIAGNOSTIC_CODE(0x0077cc00, nfs::stl::VectorFree_77cc00);
NFS_BIND_CODE(0x0077cc50, nfs::stl::VectorFree_77cc50);
NFS_DIAGNOSTIC_CODE(0x0077cc50, nfs::stl::VectorFree_77cc50);
NFS_BIND_CODE(0x0077cc90, nfs::stl::VectorFree_77cc90);
NFS_DIAGNOSTIC_CODE(0x0077cc90, nfs::stl::VectorFree_77cc90);
NFS_BIND_CODE(0x0077d250, nfs::stl::VectorFree_77d250);
NFS_DIAGNOSTIC_CODE(0x0077d250, nfs::stl::VectorFree_77d250);
NFS_BIND_CODE(0x0077d290, nfs::stl::VectorFree_77d290);
NFS_DIAGNOSTIC_CODE(0x0077d290, nfs::stl::VectorFree_77d290);
NFS_BIND_CODE(0x0077d400, nfs::stl::VectorFree_77d400);
NFS_DIAGNOSTIC_CODE(0x0077d400, nfs::stl::VectorFree_77d400);
NFS_BIND_CODE(0x004301b0, nfs::stl::VectorFree_4301b0);
NFS_DIAGNOSTIC_CODE(0x004301b0, nfs::stl::VectorFree_4301b0);
NFS_BIND_CODE(0x00432b40, nfs::stl::VectorFree_432b40);
NFS_DIAGNOSTIC_CODE(0x00432b40, nfs::stl::VectorFree_432b40);
NFS_BIND_CODE(0x00424bb0, nfs::stl::VectorFree_424bb0);
NFS_DIAGNOSTIC_CODE(0x00424bb0, nfs::stl::VectorFree_424bb0);
NFS_BIND_CODE(0x0077d1f0, nfs::stl::VectorFree_424bb0);
NFS_DIAGNOSTIC_CODE(0x0077d1f0, nfs::stl::VectorFree_424bb0);
NFS_BIND_CODE(0x00424c40, nfs::stl::VectorFree_424c40);
NFS_DIAGNOSTIC_CODE(0x00424c40, nfs::stl::VectorFree_424c40);
NFS_BIND_CODE(0x00424d50, nfs::stl::VectorFree_424d50);
NFS_DIAGNOSTIC_CODE(0x00424d50, nfs::stl::VectorFree_424d50);
NFS_BIND_CODE(0x00424da0, nfs::stl::VectorFree_424da0);
NFS_DIAGNOSTIC_CODE(0x00424da0, nfs::stl::VectorFree_424da0);
NFS_BIND_CODE(0x00424e30, nfs::stl::VectorFree_424e30);
NFS_DIAGNOSTIC_CODE(0x00424e30, nfs::stl::VectorFree_424e30);
NFS_BIND_CODE(0x00424ea0, nfs::stl::VectorFree_424ea0);
NFS_DIAGNOSTIC_CODE(0x00424ea0, nfs::stl::VectorFree_424ea0);
NFS_BIND_CODE(0x0042ca70, nfs::stl::VectorFree_42ca70);
NFS_DIAGNOSTIC_CODE(0x0042ca70, nfs::stl::VectorFree_42ca70);
NFS_BIND_CODE(0x0042cbb0, nfs::stl::VectorFree_42cbb0);
NFS_DIAGNOSTIC_CODE(0x0042cbb0, nfs::stl::VectorFree_42cbb0);
NFS_BIND_CODE(0x0042ccf0, nfs::stl::VectorFree_42ccf0);
NFS_DIAGNOSTIC_CODE(0x0042ccf0, nfs::stl::VectorFree_42ccf0);
NFS_BIND_CODE(0x0042cd30, nfs::stl::VectorFree_42cd30);
NFS_DIAGNOSTIC_CODE(0x0042cd30, nfs::stl::VectorFree_42cd30);
NFS_BIND_CODE(0x0042cda0, nfs::stl::VectorFree_42cda0);
NFS_DIAGNOSTIC_CODE(0x0042cda0, nfs::stl::VectorFree_42cda0);
NFS_BIND_CODE(0x0042cdf0, nfs::stl::VectorFree_42cdf0);
NFS_DIAGNOSTIC_CODE(0x0042cdf0, nfs::stl::VectorFree_42cdf0);
NFS_BIND_CODE(0x0042cf60, nfs::stl::VectorFree_42cf60);
NFS_DIAGNOSTIC_CODE(0x0042cf60, nfs::stl::VectorFree_42cf60);
NFS_BIND_CODE(0x0042cfd0, nfs::stl::VectorFree_42cfd0);
NFS_DIAGNOSTIC_CODE(0x0042cfd0, nfs::stl::VectorFree_42cfd0);
NFS_BIND_CODE(0x0042d010, nfs::stl::VectorFree_42d010);
NFS_DIAGNOSTIC_CODE(0x0042d010, nfs::stl::VectorFree_42d010);
NFS_BIND_CODE(0x0042ebb0, nfs::stl::VectorFree_42ebb0);
NFS_DIAGNOSTIC_CODE(0x0042ebb0, nfs::stl::VectorFree_42ebb0);
NFS_BIND_CODE(0x0042f870, nfs::stl::VectorFree_42f870);
NFS_DIAGNOSTIC_CODE(0x0042f870, nfs::stl::VectorFree_42f870);
NFS_BIND_CODE(0x0042f8b0, nfs::stl::VectorFree_42f8b0);
NFS_DIAGNOSTIC_CODE(0x0042f8b0, nfs::stl::VectorFree_42f8b0);
NFS_BIND_CODE(0x0042f8f0, nfs::stl::VectorFree_42f8f0);
NFS_DIAGNOSTIC_CODE(0x0042f8f0, nfs::stl::VectorFree_42f8f0);
NFS_BIND_CODE(0x0042f930, nfs::stl::VectorFree_42f930);
NFS_DIAGNOSTIC_CODE(0x0042f930, nfs::stl::VectorFree_42f930);
NFS_BIND_CODE(0x0042f970, nfs::stl::VectorFree_42f970);
NFS_DIAGNOSTIC_CODE(0x0042f970, nfs::stl::VectorFree_42f970);
NFS_BIND_CODE(0x0042fc70, nfs::stl::VectorFree_42fc70);
NFS_DIAGNOSTIC_CODE(0x0042fc70, nfs::stl::VectorFree_42fc70);
NFS_BIND_CODE(0x0042fcb0, nfs::stl::VectorFree_42fcb0);
NFS_DIAGNOSTIC_CODE(0x0042fcb0, nfs::stl::VectorFree_42fcb0);
NFS_BIND_CODE(0x0042fd90, nfs::stl::VectorFree_42fd90);
NFS_DIAGNOSTIC_CODE(0x0042fd90, nfs::stl::VectorFree_42fd90);
NFS_BIND_CODE(0x0042fdd0, nfs::stl::VectorFree_42fdd0);
NFS_DIAGNOSTIC_CODE(0x0042fdd0, nfs::stl::VectorFree_42fdd0);
NFS_BIND_CODE(0x0042fe10, nfs::stl::VectorFree_42fe10);
NFS_DIAGNOSTIC_CODE(0x0042fe10, nfs::stl::VectorFree_42fe10);
NFS_BIND_CODE(0x00430780, nfs::stl::VectorFree_430780);
NFS_DIAGNOSTIC_CODE(0x00430780, nfs::stl::VectorFree_430780);
NFS_BIND_CODE(0x004326b0, nfs::stl::VectorFree_4326b0);
NFS_DIAGNOSTIC_CODE(0x004326b0, nfs::stl::VectorFree_4326b0);
NFS_BIND_CODE(0x004327e0, nfs::stl::VectorFree_4327e0);
NFS_DIAGNOSTIC_CODE(0x004327e0, nfs::stl::VectorFree_4327e0);
NFS_BIND_CODE(0x00432b80, nfs::stl::VectorFree_432b80);
NFS_DIAGNOSTIC_CODE(0x00432b80, nfs::stl::VectorFree_432b80);
NFS_BIND_CODE(0x00432e50, nfs::stl::VectorFree_432e50);
NFS_DIAGNOSTIC_CODE(0x00432e50, nfs::stl::VectorFree_432e50);
NFS_BIND_CODE(0x00433cf0, nfs::stl::VectorFree_433cf0);
NFS_DIAGNOSTIC_CODE(0x00433cf0, nfs::stl::VectorFree_433cf0);
NFS_BIND_CODE(0x00433d30, nfs::stl::VectorFree_433d30);
NFS_DIAGNOSTIC_CODE(0x00433d30, nfs::stl::VectorFree_433d30);
NFS_BIND_CODE(0x00435450, nfs::stl::VectorFree_435450);
NFS_DIAGNOSTIC_CODE(0x00435450, nfs::stl::VectorFree_435450);
NFS_BIND_CODE(0x00435490, nfs::stl::VectorFree_435490);
NFS_DIAGNOSTIC_CODE(0x00435490, nfs::stl::VectorFree_435490);
NFS_BIND_CODE(0x00438150, nfs::stl::VectorFree_438150);
NFS_DIAGNOSTIC_CODE(0x00438150, nfs::stl::VectorFree_438150);
