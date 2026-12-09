#include "game/memory/pools/fast_memory.h"
#include "game/containers/linked_list.h"
#include "game/attrib/database/database.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/race/legacy/gracestatus.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// std::vector's destructor, as MSVC 7.1 instantiated it: two hundred and
// twenty-two copies between the two shapes below.
//
// A vector is four dwords — an allocator that occupies nothing, then first,
// last and end — and its destructor gives the buffer back to gFastMem and
// clears the three pointers. Everything that varies between the copies is
// what the template was instantiated with:
//
//   * where the three pointers sit inside the object, because the vector is a
//     member and MSVC inlined the destructor into the enclosing class's;
//   * the shift, which is log2 of the element size — 4, 8 or 16 bytes here;
//   * the tag, "STL" for most of them and null for the rest.
//
// The byte count handed to FastMemFree is ((end - first) >> shift) << shift,
// and it is written that way below rather than simplified. The two shifts do
// not cancel: they round the distance down to a whole number of elements. It
// cannot fail to be one already, which is why MSVC's own arithmetic survives
// unchanged here and not a simplification of it — the point of the file is to
// say what the original does.
//
// The size matters more than usual. gFastMem picks the free list from the size
// it is handed rather than from any header on the block, so a wrong number
// here does not fail: the block joins the wrong list and comes back later to
// somebody who asked for less.
//
// The second shape is the same destructor with a fixed-size buffer instead of
// a run: one element, freed by its own size, after a call into the element's
// own destructor.

// Цели этих вызовов теперь наши: по их адресам стоят наши переходы, и
// обращение через OriginalAt вернулось бы сюда же, а не в оригинал.
namespace nfs::stl {
    void NFS_THISCALL ListClear_45b1e0(void* self);
    void NFS_THISCALL ListClear_45b260(void* self);
    void NFS_THISCALL ListClear_46f880(void* self);
    void NFS_THISCALL ListClear_478fc0(void* self);
    void NFS_THISCALL ListClear_48c1e0(void* self);
    void NFS_THISCALL ListClear_4bfc60(void* self);
    void NFS_THISCALL ListClear_4c0780(void* self);
    void NFS_THISCALL ListClear_4c0800(void* self);
    void NFS_THISCALL ListClear_4ea770(void* self);
    void NFS_THISCALL ListClear_5e5c10(void* self);
    void NFS_THISCALL ListClear_5e6990(void* self);
    void NFS_THISCALL ListClear_60c450(void* self);
    void NFS_THISCALL ListClear_60c540(void* self);
    void NFS_THISCALL ListClear_629550(void* self);
    void NFS_THISCALL ListClear_635210(void* self);
    void NFS_THISCALL ListClear_66dd70(void* self);
    void NFS_THISCALL ListClear_674280(void* self);
    void NFS_THISCALL ListClear_675870(void* self);
    void NFS_THISCALL ListClear_675910(void* self);
    void NFS_THISCALL ListClear_6a5150(void* self);
    void NFS_THISCALL ListClear_6a62a0(void* self);
    void NFS_THISCALL ListClear_705390(void* self);
    void NFS_THISCALL ListClear_7053d0(void* self);
    void NFS_THISCALL ListClear_705500(void* self);
    void NFS_THISCALL ListClear_76a9f0(void* self);
    void NFS_THISCALL ListClear_771120(void* self);
}  // namespace nfs::stl

namespace nfs::stl {
namespace {

using DtorFn = void NFS_THISCALL(void*);

// The tag the containers pass. Ours is a different string at a different
// address, which is safe because nothing reads it back.
inline const char* const kStlTag = "STL";

inline unsigned char* Byte(void* self, unsigned offset) {
    return static_cast<unsigned char*>(self) + offset;
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(Byte(self, offset));
}

}  // namespace

// 0x005EEB40  first at +0x19ac, end at +0x19b4, element 4 bytes
void NFS_THISCALL GRaceStatus_ClearCheckpoints(void* self) {
    auto* const race_status = static_cast<::nfs::race::GRaceStatus*>(self);
    unsigned char* const first = At<unsigned char*>(self, 0x19ac);
    if (first != nullptr) {
        const int count =
            static_cast<int>(At<unsigned char*>(self, 0x19b4) - first) >> 2;
        memory::FastMemFree(memory::kFastMem, first,
                            static_cast<unsigned>(count << 2), nullptr);
    }
    At<unsigned>(self, 0x19ac) = 0;
    race_status->field_19b0 = 0;
    At<unsigned>(self, 0x19b4) = 0;
}

// 0x0077D3C0  first at +0x04, end at +0x0c, element 4 bytes
void NFS_THISCALL VectorFree_77d3c0([[maybe_unused]] void* self) {
    // The EH action's incidental EAX is recorded by the following NLG notify.
    // Keep the original frame, raw size arithmetic, flags and register reply.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push esi\n\t"  // 0x0077D3C0
        "mov esi,ecx\n\t"  // 0x0077D3C1
        "mov eax,DWORD PTR [esi+0x4]\n\t"  // 0x0077D3C3
        "test eax,eax\n\t"  // 0x0077D3C6
        "je L_free_77d3c0_clear_%=\n\t"  // 0x0077D3C8
        "mov ecx,DWORD PTR [esi+0xc]\n\t"  // 0x0077D3CA
        "sub ecx,eax\n\t"  // 0x0077D3CD
        "sar ecx,0x2\n\t"  // 0x0077D3CF
        "push 0x0\n\t"  // 0x0077D3D2
        "shl ecx,0x2\n\t"  // 0x0077D3D4
        "push ecx\n\t"  // 0x0077D3D7
        "push eax\n\t"  // 0x0077D3D8
        "mov ecx,offset " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"  // 0x00925B30
        "call " NFS_ASM_CODE(6095728) "\n\t"  // 0x005D0370
        "L_free_77d3c0_clear_%=:\n\t"
        "mov DWORD PTR [esi+0x4],0x0\n\t"  // 0x0077D3E3
        "mov DWORD PTR [esi+0x8],0x0\n\t"  // 0x0077D3EA
        "mov DWORD PTR [esi+0xc],0x0\n\t"  // 0x0077D3F1
        "pop esi\n\t"  // 0x0077D3F8
        "ret\n\t"  // 0x0077D3F9
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x0045B1B0  12 bytes
void NFS_THISCALL ElementFree_45b1b0(void* self) {
    static_cast<attrib::List*>(self)->Release();
}

// 0x0045B230  12 bytes
void NFS_THISCALL ElementFree_45b230(void* self) {
    static_cast<attrib::List*>(self)->Release();
}

// 0x00478D60  12 bytes
void NFS_THISCALL ElementFree_478d60(void* self) {
    nfs::stl::ListClear_46f880(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0047B8F0  12 bytes
void NFS_THISCALL ElementFree_47b8f0(void* self) {
    nfs::stl::ListClear_478fc0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00483EB0  12 bytes
void NFS_THISCALL ElementFree_483eb0(void* self) {
    nfs::stl::ListClear_46f880(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00483FA0  12 bytes
void NFS_THISCALL ElementFree_483fa0(void* self) {
    nfs::stl::ListClear_478fc0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00484030  12 bytes
void NFS_THISCALL ElementFree_484030(void* self) {
    nfs::stl::ListClear_478fc0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004840B0  12 bytes
void NFS_THISCALL ElementFree_4840b0(void* self) {
    nfs::stl::ListClear_46f880(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004840F0  12 bytes
void NFS_THISCALL ElementFree_4840f0(void* self) {
    nfs::stl::ListClear_46f880(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0048C590  12 bytes
void NFS_THISCALL ElementFree_48c590(void* self) {
    nfs::stl::ListClear_48c1e0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0048C970  12 bytes
void NFS_THISCALL ElementFree_48c970(void* self) {
    nfs::stl::ListClear_48c1e0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0048C9C0  12 bytes
void NFS_THISCALL ElementFree_48c9c0(void* self) {
    nfs::stl::ListClear_48c1e0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0048CA10  12 bytes
void NFS_THISCALL ElementFree_48ca10(void* self) {
    nfs::stl::ListClear_48c1e0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004C00E0  48 bytes
void NFS_THISCALL ElementFree_4c00e0(void* self) {
    nfs::stl::ListClear_4bfc60(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x30, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004C6B00  16 bytes
void NFS_THISCALL ElementFree_4c6b00(void* self) {
    nfs::stl::ListClear_4c0780(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x10, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004C6B30  12 bytes
void NFS_THISCALL ElementFree_4c6b30(void* self) {
    nfs::stl::ListClear_4c0800(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004CB7E0  48 bytes
void NFS_THISCALL ElementFree_4cb7e0(void* self) {
    nfs::stl::ListClear_4bfc60(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x30, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004CB880  16 bytes
void NFS_THISCALL ElementFree_4cb880(void* self) {
    nfs::stl::ListClear_4c0780(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x10, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004CB8D0  12 bytes
void NFS_THISCALL ElementFree_4cb8d0(void* self) {
    nfs::stl::ListClear_4c0800(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}



// 0x004CC550  48 bytes
void NFS_THISCALL ElementFree_4cc550(void* self) {
    nfs::stl::ListClear_4bfc60(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x30, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004CC670  16 bytes
void NFS_THISCALL ElementFree_4cc670(void* self) {
    nfs::stl::ListClear_4c0780(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x10, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004CC730  12 bytes
void NFS_THISCALL ElementFree_4cc730(void* self) {
    nfs::stl::ListClear_4c0800(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}



// 0x004CCD60  48 bytes
void NFS_THISCALL ElementFree_4ccd60(void* self) {
    nfs::stl::ListClear_4bfc60(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x30, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}





// 0x004EAAB0  12 bytes
void NFS_THISCALL ElementFree_4eaab0(void* self) {
    nfs::stl::ListClear_4ea770(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004F5090  12 bytes
void NFS_THISCALL ElementFree_4f5090(void* self) {
    nfs::stl::ListClear_4ea770(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x004F5290  12 bytes
void NFS_THISCALL ElementFree_4f5290(void* self) {
    nfs::stl::ListClear_4ea770(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x005E60F0  12 bytes
void NFS_THISCALL ElementFree_5e60f0(void* self) {
    nfs::stl::ListClear_5e5c10(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x005EA880  12 bytes
void NFS_THISCALL ElementFree_5ea880(void* self) {
    nfs::stl::ListClear_5e6990(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x005EE380  12 bytes
void NFS_THISCALL ElementFree_5ee380(void* self) {
    nfs::stl::ListClear_5e5c10(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x005EE450  12 bytes
void NFS_THISCALL ElementFree_5ee450(void* self) {
    nfs::stl::ListClear_5e6990(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x005EEC70  12 bytes
void NFS_THISCALL ElementFree_5eec70(void* self) {
    nfs::stl::ListClear_5e5c10(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x005EEED0  12 bytes
void NFS_THISCALL ElementFree_5eeed0(void* self) {
    nfs::stl::ListClear_5e6990(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0060C700  12 bytes
void NFS_THISCALL ElementFree_60c700(void* self) {
    nfs::stl::ListClear_60c450(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0060C840  12 bytes
void NFS_THISCALL ElementFree_60c840(void* self) {
    nfs::stl::ListClear_60c540(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00613430  12 bytes
void NFS_THISCALL ElementFree_613430(void* self) {
    nfs::stl::ListClear_60c450(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00613500  12 bytes
void NFS_THISCALL ElementFree_613500(void* self) {
    nfs::stl::ListClear_60c540(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006136E0  12 bytes
void NFS_THISCALL ElementFree_6136e0(void* self) {
    nfs::stl::ListClear_60c450(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00613790  12 bytes
void NFS_THISCALL ElementFree_613790(void* self) {
    nfs::stl::ListClear_60c540(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00635170  28 bytes
void NFS_THISCALL ElementFree_635170(void* self) {
    nfs::stl::ListClear_629550(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x1c, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0063FB80  36 bytes
void NFS_THISCALL ElementFree_63fb80(void* self) {
    nfs::stl::ListClear_635210(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x24, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0063FD60  12 bytes
void NFS_THISCALL ElementFree_63fd60(void* self) {
    static_cast<containers::NodeList*>(self)->ClearValueNodes();
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006445B0  36 bytes
void NFS_THISCALL ElementFree_6445b0(void* self) {
    nfs::stl::ListClear_635210(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x24, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006446A0  28 bytes
void NFS_THISCALL ElementFree_6446a0(void* self) {
    nfs::stl::ListClear_629550(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x1c, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006446F0  12 bytes
void NFS_THISCALL ElementFree_6446f0(void* self) {
    static_cast<containers::NodeList*>(self)->ClearValueNodes();
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00644AB0  36 bytes
void NFS_THISCALL ElementFree_644ab0(void* self) {
    nfs::stl::ListClear_635210(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x24, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00644AE0  36 bytes
void NFS_THISCALL ElementFree_644ae0(void* self) {
    nfs::stl::ListClear_635210(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x24, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00644D60  12 bytes
void NFS_THISCALL ElementFree_644d60(void* self) {
    static_cast<containers::NodeList*>(self)->ClearValueNodes();
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00644DE0  28 bytes
void NFS_THISCALL ElementFree_644de0(void* self) {
    nfs::stl::ListClear_629550(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x1c, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00644E10  28 bytes
void NFS_THISCALL ElementFree_644e10(void* self) {
    nfs::stl::ListClear_629550(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x1c, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00674A70  12 bytes
void NFS_THISCALL ElementFree_674a70(void* self) {
    nfs::stl::ListClear_66dd70(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00674BF0  20 bytes
void NFS_THISCALL ElementFree_674bf0(void* self) {
    nfs::stl::ListClear_674280(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x14, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0067A950  52 bytes
void NFS_THISCALL ElementFree_67a950(void* self) {
    nfs::stl::ListClear_675870(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x34, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0067A9A0  12 bytes
void NFS_THISCALL ElementFree_67a9a0(void* self) {
    nfs::stl::ListClear_675910(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00680020  12 bytes
void NFS_THISCALL ElementFree_680020(void* self) {
    nfs::stl::ListClear_66dd70(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00680070  20 bytes
void NFS_THISCALL ElementFree_680070(void* self) {
    nfs::stl::ListClear_674280(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x14, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00680170  52 bytes
void NFS_THISCALL ElementFree_680170(void* self) {
    nfs::stl::ListClear_675870(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x34, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006804A0  12 bytes
void NFS_THISCALL ElementFree_6804a0(void* self) {
    nfs::stl::ListClear_675910(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00680810  20 bytes
void NFS_THISCALL ElementFree_680810(void* self) {
    nfs::stl::ListClear_674280(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x14, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006809C0  12 bytes
void NFS_THISCALL ElementFree_6809c0(void* self) {
    nfs::stl::ListClear_66dd70(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00680BB0  52 bytes
void NFS_THISCALL ElementFree_680bb0(void* self) {
    nfs::stl::ListClear_675870(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x34, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00680FF0  12 bytes
void NFS_THISCALL ElementFree_680ff0(void* self) {
    nfs::stl::ListClear_675910(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006812B0  12 bytes
void NFS_THISCALL ElementFree_6812b0(void* self) {
    nfs::stl::ListClear_66dd70(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00681730  12 bytes
void NFS_THISCALL ElementFree_681730(void* self) {
    nfs::stl::ListClear_675910(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006A6000  12 bytes
void NFS_THISCALL ElementFree_6a6000(void* self) {
    nfs::stl::ListClear_6a5150(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006B0FA0  12 bytes
void NFS_THISCALL ElementFree_6b0fa0(void* self) {
    nfs::stl::ListClear_6a62a0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006B74C0  12 bytes
void NFS_THISCALL ElementFree_6b74c0(void* self) {
    nfs::stl::ListClear_6a62a0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006B7510  12 bytes
void NFS_THISCALL ElementFree_6b7510(void* self) {
    nfs::stl::ListClear_6a5150(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006B87A0  12 bytes
void NFS_THISCALL ElementFree_6b87a0(void* self) {
    nfs::stl::ListClear_6a62a0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x006B8DB0  12 bytes
void NFS_THISCALL ElementFree_6b8db0(void* self) {
    nfs::stl::ListClear_6a5150(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00705840  24 bytes
void NFS_THISCALL ElementFree_705840(void* self) {
    nfs::stl::ListClear_705390(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x18, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00705890  12 bytes
void NFS_THISCALL ElementFree_705890(void* self) {
    nfs::stl::ListClear_7053d0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00705A40  12 bytes
void NFS_THISCALL ElementFree_705a40(void* self) {
    nfs::stl::ListClear_705500(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0070DD20  24 bytes
void NFS_THISCALL ElementFree_70dd20(void* self) {
    nfs::stl::ListClear_705390(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x18, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0070DD70  12 bytes
void NFS_THISCALL ElementFree_70dd70(void* self) {
    nfs::stl::ListClear_7053d0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0070DE60  12 bytes
void NFS_THISCALL ElementFree_70de60(void* self) {
    nfs::stl::ListClear_705500(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0070E4F0  12 bytes
void NFS_THISCALL ElementFree_70e4f0(void* self) {
    nfs::stl::ListClear_7053d0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0070E850  12 bytes
void NFS_THISCALL ElementFree_70e850(void* self) {
    nfs::stl::ListClear_705500(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0xc, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0070EA00  24 bytes
void NFS_THISCALL ElementFree_70ea00(void* self) {
    nfs::stl::ListClear_705390(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x18, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x007715A0  16 bytes
void NFS_THISCALL ElementFree_7715a0(void* self) {
    nfs::stl::ListClear_76a9f0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x10, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x00771620  72 bytes
void NFS_THISCALL ElementFree_771620(void* self) {
    nfs::stl::ListClear_771120(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x48, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0077CF20  16 bytes
void NFS_THISCALL ElementFree_77cf20(void* self) {
    nfs::stl::ListClear_76a9f0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x10, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0077CF70  72 bytes
void NFS_THISCALL ElementFree_77cf70(void* self) {
    nfs::stl::ListClear_771120(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x48, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0077D300  16 bytes
void NFS_THISCALL ElementFree_77d300(void* self) {
    nfs::stl::ListClear_76a9f0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x10, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// 0x0077D470  16 bytes
void NFS_THISCALL ElementFree_77d470(void* self) {
    nfs::stl::ListClear_76a9f0(self);
    unsigned char* const block = At<unsigned char*>(self, 0x04);
    if (block != nullptr) {
        memory::FastMemFree(memory::kFastMem, block, 0x10, nullptr);
    }
    At<unsigned>(self, 0x04) = 0;
}

// Two more of the same shape, found by the skeleton sweep.

}  // namespace nfs::stl

NFS_BIND_CODE(0x005eeb40, nfs::stl::GRaceStatus_ClearCheckpoints);
NFS_DIAGNOSTIC_CODE(0x005eeb40, nfs::stl::GRaceStatus_ClearCheckpoints);
NFS_BIND_CODE(0x0077d3c0, nfs::stl::VectorFree_77d3c0);
NFS_DIAGNOSTIC_CODE(0x0077d3c0, nfs::stl::VectorFree_77d3c0);
NFS_BIND_CODE(0x0045b1b0, nfs::stl::ElementFree_45b1b0);
NFS_DIAGNOSTIC_CODE(0x0045b1b0, nfs::stl::ElementFree_45b1b0);
NFS_BIND_CODE(0x0045b230, nfs::stl::ElementFree_45b230);
NFS_DIAGNOSTIC_CODE(0x0045b230, nfs::stl::ElementFree_45b230);
NFS_BIND_CODE(0x00478d60, nfs::stl::ElementFree_478d60);
NFS_DIAGNOSTIC_CODE(0x00478d60, nfs::stl::ElementFree_478d60);
NFS_BIND_CODE(0x0047b8f0, nfs::stl::ElementFree_47b8f0);
NFS_DIAGNOSTIC_CODE(0x0047b8f0, nfs::stl::ElementFree_47b8f0);
NFS_BIND_CODE(0x00483eb0, nfs::stl::ElementFree_483eb0);
NFS_DIAGNOSTIC_CODE(0x00483eb0, nfs::stl::ElementFree_483eb0);
NFS_BIND_CODE(0x00483fa0, nfs::stl::ElementFree_483fa0);
NFS_DIAGNOSTIC_CODE(0x00483fa0, nfs::stl::ElementFree_483fa0);
NFS_BIND_CODE(0x00484030, nfs::stl::ElementFree_484030);
NFS_DIAGNOSTIC_CODE(0x00484030, nfs::stl::ElementFree_484030);
NFS_BIND_CODE(0x004840b0, nfs::stl::ElementFree_4840b0);
NFS_DIAGNOSTIC_CODE(0x004840b0, nfs::stl::ElementFree_4840b0);
NFS_BIND_CODE(0x004840f0, nfs::stl::ElementFree_4840f0);
NFS_DIAGNOSTIC_CODE(0x004840f0, nfs::stl::ElementFree_4840f0);
NFS_BIND_CODE(0x0048c590, nfs::stl::ElementFree_48c590);
NFS_DIAGNOSTIC_CODE(0x0048c590, nfs::stl::ElementFree_48c590);
NFS_BIND_CODE(0x0048c970, nfs::stl::ElementFree_48c970);
NFS_DIAGNOSTIC_CODE(0x0048c970, nfs::stl::ElementFree_48c970);
NFS_BIND_CODE(0x0048c9c0, nfs::stl::ElementFree_48c9c0);
NFS_DIAGNOSTIC_CODE(0x0048c9c0, nfs::stl::ElementFree_48c9c0);
NFS_BIND_CODE(0x0048ca10, nfs::stl::ElementFree_48ca10);
NFS_DIAGNOSTIC_CODE(0x0048ca10, nfs::stl::ElementFree_48ca10);
NFS_BIND_CODE(0x004c00e0, nfs::stl::ElementFree_4c00e0);
NFS_DIAGNOSTIC_CODE(0x004c00e0, nfs::stl::ElementFree_4c00e0);
NFS_BIND_CODE(0x004c6b00, nfs::stl::ElementFree_4c6b00);
NFS_DIAGNOSTIC_CODE(0x004c6b00, nfs::stl::ElementFree_4c6b00);
NFS_BIND_CODE(0x004c6b30, nfs::stl::ElementFree_4c6b30);
NFS_DIAGNOSTIC_CODE(0x004c6b30, nfs::stl::ElementFree_4c6b30);
NFS_BIND_CODE(0x004cb7e0, nfs::stl::ElementFree_4cb7e0);
NFS_DIAGNOSTIC_CODE(0x004cb7e0, nfs::stl::ElementFree_4cb7e0);
NFS_BIND_CODE(0x004cb880, nfs::stl::ElementFree_4cb880);
NFS_DIAGNOSTIC_CODE(0x004cb880, nfs::stl::ElementFree_4cb880);
NFS_BIND_CODE(0x004cb8d0, nfs::stl::ElementFree_4cb8d0);
NFS_DIAGNOSTIC_CODE(0x004cb8d0, nfs::stl::ElementFree_4cb8d0);
NFS_BIND_CODE(0x004cc550, nfs::stl::ElementFree_4cc550);
NFS_DIAGNOSTIC_CODE(0x004cc550, nfs::stl::ElementFree_4cc550);
NFS_BIND_CODE(0x004cc670, nfs::stl::ElementFree_4cc670);
NFS_DIAGNOSTIC_CODE(0x004cc670, nfs::stl::ElementFree_4cc670);
NFS_BIND_CODE(0x004cc730, nfs::stl::ElementFree_4cc730);
NFS_DIAGNOSTIC_CODE(0x004cc730, nfs::stl::ElementFree_4cc730);
NFS_BIND_CODE(0x004ccd60, nfs::stl::ElementFree_4ccd60);
NFS_DIAGNOSTIC_CODE(0x004ccd60, nfs::stl::ElementFree_4ccd60);
NFS_BIND_CODE(0x004eaab0, nfs::stl::ElementFree_4eaab0);
NFS_DIAGNOSTIC_CODE(0x004eaab0, nfs::stl::ElementFree_4eaab0);
NFS_BIND_CODE(0x004f5090, nfs::stl::ElementFree_4f5090);
NFS_DIAGNOSTIC_CODE(0x004f5090, nfs::stl::ElementFree_4f5090);
NFS_BIND_CODE(0x004f5290, nfs::stl::ElementFree_4f5290);
NFS_DIAGNOSTIC_CODE(0x004f5290, nfs::stl::ElementFree_4f5290);
NFS_BIND_CODE(0x005e60f0, nfs::stl::ElementFree_5e60f0);
NFS_DIAGNOSTIC_CODE(0x005e60f0, nfs::stl::ElementFree_5e60f0);
NFS_BIND_CODE(0x005ea880, nfs::stl::ElementFree_5ea880);
NFS_DIAGNOSTIC_CODE(0x005ea880, nfs::stl::ElementFree_5ea880);
NFS_BIND_CODE(0x005ee380, nfs::stl::ElementFree_5ee380);
NFS_DIAGNOSTIC_CODE(0x005ee380, nfs::stl::ElementFree_5ee380);
NFS_BIND_CODE(0x005ee450, nfs::stl::ElementFree_5ee450);
NFS_DIAGNOSTIC_CODE(0x005ee450, nfs::stl::ElementFree_5ee450);
NFS_BIND_CODE(0x005eec70, nfs::stl::ElementFree_5eec70);
NFS_DIAGNOSTIC_CODE(0x005eec70, nfs::stl::ElementFree_5eec70);
NFS_BIND_CODE(0x005eeed0, nfs::stl::ElementFree_5eeed0);
NFS_DIAGNOSTIC_CODE(0x005eeed0, nfs::stl::ElementFree_5eeed0);
NFS_BIND_CODE(0x0060c700, nfs::stl::ElementFree_60c700);
NFS_DIAGNOSTIC_CODE(0x0060c700, nfs::stl::ElementFree_60c700);
NFS_BIND_CODE(0x0060c840, nfs::stl::ElementFree_60c840);
NFS_DIAGNOSTIC_CODE(0x0060c840, nfs::stl::ElementFree_60c840);
NFS_BIND_CODE(0x00613430, nfs::stl::ElementFree_613430);
NFS_DIAGNOSTIC_CODE(0x00613430, nfs::stl::ElementFree_613430);
NFS_BIND_CODE(0x00613500, nfs::stl::ElementFree_613500);
NFS_DIAGNOSTIC_CODE(0x00613500, nfs::stl::ElementFree_613500);
NFS_BIND_CODE(0x006136e0, nfs::stl::ElementFree_6136e0);
NFS_DIAGNOSTIC_CODE(0x006136e0, nfs::stl::ElementFree_6136e0);
NFS_BIND_CODE(0x00613790, nfs::stl::ElementFree_613790);
NFS_DIAGNOSTIC_CODE(0x00613790, nfs::stl::ElementFree_613790);
NFS_BIND_CODE(0x00635170, nfs::stl::ElementFree_635170);
NFS_DIAGNOSTIC_CODE(0x00635170, nfs::stl::ElementFree_635170);
NFS_BIND_CODE(0x0063fb80, nfs::stl::ElementFree_63fb80);
NFS_DIAGNOSTIC_CODE(0x0063fb80, nfs::stl::ElementFree_63fb80);
NFS_BIND_CODE(0x0063fd60, nfs::stl::ElementFree_63fd60);
NFS_DIAGNOSTIC_CODE(0x0063fd60, nfs::stl::ElementFree_63fd60);
NFS_BIND_CODE(0x006445b0, nfs::stl::ElementFree_6445b0);
NFS_DIAGNOSTIC_CODE(0x006445b0, nfs::stl::ElementFree_6445b0);
NFS_BIND_CODE(0x006446a0, nfs::stl::ElementFree_6446a0);
NFS_DIAGNOSTIC_CODE(0x006446a0, nfs::stl::ElementFree_6446a0);
NFS_BIND_CODE(0x006446f0, nfs::stl::ElementFree_6446f0);
NFS_DIAGNOSTIC_CODE(0x006446f0, nfs::stl::ElementFree_6446f0);
NFS_BIND_CODE(0x00644ab0, nfs::stl::ElementFree_644ab0);
NFS_DIAGNOSTIC_CODE(0x00644ab0, nfs::stl::ElementFree_644ab0);
NFS_BIND_CODE(0x00644ae0, nfs::stl::ElementFree_644ae0);
NFS_DIAGNOSTIC_CODE(0x00644ae0, nfs::stl::ElementFree_644ae0);
NFS_BIND_CODE(0x00644d60, nfs::stl::ElementFree_644d60);
NFS_DIAGNOSTIC_CODE(0x00644d60, nfs::stl::ElementFree_644d60);
NFS_BIND_CODE(0x00644de0, nfs::stl::ElementFree_644de0);
NFS_DIAGNOSTIC_CODE(0x00644de0, nfs::stl::ElementFree_644de0);
NFS_BIND_CODE(0x00644e10, nfs::stl::ElementFree_644e10);
NFS_DIAGNOSTIC_CODE(0x00644e10, nfs::stl::ElementFree_644e10);
NFS_BIND_CODE(0x00674a70, nfs::stl::ElementFree_674a70);
NFS_DIAGNOSTIC_CODE(0x00674a70, nfs::stl::ElementFree_674a70);
NFS_BIND_CODE(0x00674bf0, nfs::stl::ElementFree_674bf0);
NFS_DIAGNOSTIC_CODE(0x00674bf0, nfs::stl::ElementFree_674bf0);
NFS_BIND_CODE(0x0067a950, nfs::stl::ElementFree_67a950);
NFS_DIAGNOSTIC_CODE(0x0067a950, nfs::stl::ElementFree_67a950);
NFS_BIND_CODE(0x0067a9a0, nfs::stl::ElementFree_67a9a0);
NFS_DIAGNOSTIC_CODE(0x0067a9a0, nfs::stl::ElementFree_67a9a0);
NFS_BIND_CODE(0x00680020, nfs::stl::ElementFree_680020);
NFS_DIAGNOSTIC_CODE(0x00680020, nfs::stl::ElementFree_680020);
NFS_BIND_CODE(0x00680070, nfs::stl::ElementFree_680070);
NFS_DIAGNOSTIC_CODE(0x00680070, nfs::stl::ElementFree_680070);
NFS_BIND_CODE(0x00680170, nfs::stl::ElementFree_680170);
NFS_DIAGNOSTIC_CODE(0x00680170, nfs::stl::ElementFree_680170);
NFS_BIND_CODE(0x006804a0, nfs::stl::ElementFree_6804a0);
NFS_DIAGNOSTIC_CODE(0x006804a0, nfs::stl::ElementFree_6804a0);
NFS_BIND_CODE(0x00680810, nfs::stl::ElementFree_680810);
NFS_DIAGNOSTIC_CODE(0x00680810, nfs::stl::ElementFree_680810);
NFS_BIND_CODE(0x006809c0, nfs::stl::ElementFree_6809c0);
NFS_DIAGNOSTIC_CODE(0x006809c0, nfs::stl::ElementFree_6809c0);
NFS_BIND_CODE(0x00680bb0, nfs::stl::ElementFree_680bb0);
NFS_DIAGNOSTIC_CODE(0x00680bb0, nfs::stl::ElementFree_680bb0);
NFS_BIND_CODE(0x00680ff0, nfs::stl::ElementFree_680ff0);
NFS_DIAGNOSTIC_CODE(0x00680ff0, nfs::stl::ElementFree_680ff0);
NFS_BIND_CODE(0x006812b0, nfs::stl::ElementFree_6812b0);
NFS_DIAGNOSTIC_CODE(0x006812b0, nfs::stl::ElementFree_6812b0);
NFS_BIND_CODE(0x00681730, nfs::stl::ElementFree_681730);
NFS_DIAGNOSTIC_CODE(0x00681730, nfs::stl::ElementFree_681730);
NFS_BIND_CODE(0x006a6000, nfs::stl::ElementFree_6a6000);
NFS_DIAGNOSTIC_CODE(0x006a6000, nfs::stl::ElementFree_6a6000);
NFS_BIND_CODE(0x006b0fa0, nfs::stl::ElementFree_6b0fa0);
NFS_DIAGNOSTIC_CODE(0x006b0fa0, nfs::stl::ElementFree_6b0fa0);
NFS_BIND_CODE(0x006b74c0, nfs::stl::ElementFree_6b74c0);
NFS_DIAGNOSTIC_CODE(0x006b74c0, nfs::stl::ElementFree_6b74c0);
NFS_BIND_CODE(0x006b7510, nfs::stl::ElementFree_6b7510);
NFS_DIAGNOSTIC_CODE(0x006b7510, nfs::stl::ElementFree_6b7510);
NFS_BIND_CODE(0x006b87a0, nfs::stl::ElementFree_6b87a0);
NFS_DIAGNOSTIC_CODE(0x006b87a0, nfs::stl::ElementFree_6b87a0);
NFS_BIND_CODE(0x006b8db0, nfs::stl::ElementFree_6b8db0);
NFS_DIAGNOSTIC_CODE(0x006b8db0, nfs::stl::ElementFree_6b8db0);
NFS_BIND_CODE(0x00705840, nfs::stl::ElementFree_705840);
NFS_DIAGNOSTIC_CODE(0x00705840, nfs::stl::ElementFree_705840);
NFS_BIND_CODE(0x00705890, nfs::stl::ElementFree_705890);
NFS_DIAGNOSTIC_CODE(0x00705890, nfs::stl::ElementFree_705890);
NFS_BIND_CODE(0x00705a40, nfs::stl::ElementFree_705a40);
NFS_DIAGNOSTIC_CODE(0x00705a40, nfs::stl::ElementFree_705a40);
NFS_BIND_CODE(0x0070dd20, nfs::stl::ElementFree_70dd20);
NFS_DIAGNOSTIC_CODE(0x0070dd20, nfs::stl::ElementFree_70dd20);
NFS_BIND_CODE(0x0070dd70, nfs::stl::ElementFree_70dd70);
NFS_DIAGNOSTIC_CODE(0x0070dd70, nfs::stl::ElementFree_70dd70);
NFS_BIND_CODE(0x0070de60, nfs::stl::ElementFree_70de60);
NFS_DIAGNOSTIC_CODE(0x0070de60, nfs::stl::ElementFree_70de60);
NFS_BIND_CODE(0x0070e4f0, nfs::stl::ElementFree_70e4f0);
NFS_DIAGNOSTIC_CODE(0x0070e4f0, nfs::stl::ElementFree_70e4f0);
NFS_BIND_CODE(0x0070e850, nfs::stl::ElementFree_70e850);
NFS_DIAGNOSTIC_CODE(0x0070e850, nfs::stl::ElementFree_70e850);
NFS_BIND_CODE(0x0070ea00, nfs::stl::ElementFree_70ea00);
NFS_DIAGNOSTIC_CODE(0x0070ea00, nfs::stl::ElementFree_70ea00);
NFS_BIND_CODE(0x007715a0, nfs::stl::ElementFree_7715a0);
NFS_DIAGNOSTIC_CODE(0x007715a0, nfs::stl::ElementFree_7715a0);
NFS_BIND_CODE(0x00771620, nfs::stl::ElementFree_771620);
NFS_DIAGNOSTIC_CODE(0x00771620, nfs::stl::ElementFree_771620);
NFS_BIND_CODE(0x0077cf20, nfs::stl::ElementFree_77cf20);
NFS_DIAGNOSTIC_CODE(0x0077cf20, nfs::stl::ElementFree_77cf20);
NFS_BIND_CODE(0x0077cf70, nfs::stl::ElementFree_77cf70);
NFS_DIAGNOSTIC_CODE(0x0077cf70, nfs::stl::ElementFree_77cf70);
NFS_BIND_CODE(0x0077d300, nfs::stl::ElementFree_77d300);
NFS_DIAGNOSTIC_CODE(0x0077d300, nfs::stl::ElementFree_77d300);
NFS_BIND_CODE(0x0077d470, nfs::stl::ElementFree_77d470);
NFS_DIAGNOSTIC_CODE(0x0077d470, nfs::stl::ElementFree_77d470);

// Batch 19. The same first shape again: `make twins` could not see these
// because the call to FastMemFree is relative and its bytes differ with the
// address, and the shape sweep found them by the instruction skeleton.
