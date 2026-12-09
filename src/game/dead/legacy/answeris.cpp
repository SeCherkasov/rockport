#include "game/memory/pools/objpool.h"
#include "game/frontend/screens/movie_request_state.h"
#include "game/memory/runtime_memory.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/anim/original_data/objects.h"
#include "game/audio/original_data/objects.h"

namespace nfs::attrib {

void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);

}  // namespace nfs::attrib

namespace nfs::memory {

void* HeapAlloc(unsigned size, unsigned flags);
void HeapFree(void* block);

}  // namespace nfs::memory

namespace nfs::str {

char* CopyN(char* dst, const char* src, unsigned count);

}  // namespace nfs::str

namespace nfs::shape20 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// A state is asked for and compared with one value. The original spells the
// comparison with `neg`/`sbb`, which is the compiler's way of writing a
// boolean, not a subtraction anybody reads.
template <unsigned Target, unsigned Value>
int AnswerIs() {
    return CodeAt<unsigned()>(Target)() == Value;
}

// One argument handed on unchanged; the callee takes it off the stack itself in
// neither case, so the wrapper is the one that carries the `ret 4`.
template <unsigned Target>
void NFS_STDCALL ForwardOneAt(void* value) {
    CodeAt<void(void*)>(Target)(value);
}

template <unsigned Field, unsigned Target>
void* ForwardFieldSecond(void* first, void* owner) {
    return CodeAt<void*(void*, void*)>(Target)(first,
                                               At<void*>(owner, Field));
}

// The argument goes first and a part of the object second.
template <unsigned Field, unsigned Target>
void NFS_THISCALL CallWithFieldPtr(void* self, void* value) {
    CodeAt<void(void*, void*)>(Target)(
        value, static_cast<unsigned char*>(self) + Field);
}

// What the field holds is let go if it holds anything, and handed back either
// way. The field itself is left alone -- the original does not clear it.
//
// The letting go is a method OF THIS OBJECT, not a free function: the original
// (0x005AEF90) writes `push esi; call 0x5aef40` and hands ecx over untouched,
// and the target opens on `cmp eax,DWORD PTR [ecx+0x8]` -- it unlinks the
// value from this object's own list. Declared `NFS_STDCALL` here, the object
// never arrived and the target read its list head out of whatever GCC had
// left in ecx. Nothing could see it: the address is a template parameter, and
// until 7 September 2026 `make livein` needed a literal.
template <unsigned Field, unsigned Target>
void* NFS_THISCALL ReleaseFieldIfSet(void* self) {
    void* const value = At<void*>(self, Field);
    if (value != nullptr) {
        CodeAt<void NFS_THISCALL(void*, void*)>(Target)(self, value);
    }
    return value;
}

// The owner arrives in ecx from our own caller and is handed on the same way:
// the original never writes it, and the lookup takes it as `this`.
template <unsigned Key, auto Fallback>
void* NFS_THISCALL AttribValueOrConst(void* owner) {
    void* const value = ::nfs::attrib::GetValuePtr(owner, Key, 0);
    return value != nullptr ? value : reinterpret_cast<void*>(Fallback.Address());
}

// A name is copied into a buffer that lives at a fixed address and holds the
// word "unknown" until something better arrives.
// The fixed-name buffers below have physical char-array declarations. Keep
// the original address-based path for every other template instantiation.
template <unsigned Buffer, unsigned Count>
void CopyIntoBuffer(const char* source) {
    if constexpr (Buffer == 0x8f3750u) {
        static_assert(Count == sizeof(::nfs::copy::Data_008F3750::text));
        ::nfs::str::CopyN(&NFS_OBJ(data_008F3750, .text[0]), source, Count - 1u);
        NFS_OBJ(data_008F3750, .text[Count - 1u]) = '\0';
    } else if constexpr (Buffer == 0x8f3790u) {
        static_assert(Count == sizeof(::nfs::copy::Data_008F3790::text));
        ::nfs::str::CopyN(&NFS_OBJ(data_008F3790, .text[0]), source, Count - 1u);
        NFS_OBJ(data_008F3790, .text[Count - 1u]) = '\0';
    } else if constexpr (Buffer == 0x8f3f40u) {
        static_assert(Count == sizeof(::nfs::frontend::MovieRequestState::Name));
        ::nfs::frontend::MovieRequestState::CopyBounded(
            ::nfs::frontend::MovieRequestState::LoadingName(), source);
    } else if constexpr (Buffer == 0x8f3f80u) {
        static_assert(Count == sizeof(::nfs::frontend::MovieRequestState::Name));
        ::nfs::frontend::MovieRequestState::CopyBounded(
            ::nfs::frontend::MovieRequestState::TutorialName(), source);
    } else {
        ::nfs::str::CopyN(reinterpret_cast<char*>(NFS_DATA(Buffer)), source, Count);
    }
}

// Back to the pool it came from, and the pool is named by a global rather than
// by the block's own header: `FastMem::Free` counts the free list from the size
// it is given, so a block returned to the wrong pool falls over later and
// elsewhere.
template <auto Pool>
void PoolFreeFrom(void* block) {
    ::nfs::memory::ObjPool::ReleaseObjectTo(
        *reinterpret_cast<::nfs::memory::ObjPool**>(Pool.Address()), block);
}

// The argument is turned into something else and that goes to the object.
template <unsigned First, unsigned Second>
void NFS_THISCALL MapThenCall(void* self, void* value) {
    void* const mapped = CodeAt<void*(void*)>(First)(value);
    CodeAt<void NFS_THISCALL(void*, void*)>(Second)(self, mapped);
}

// The answer is the target's own: 0x0045d9a0 and its neighbour are the
// scrambling pair, and every caller of 0x004aecf0 reads what they left in eax.
template <unsigned Second, unsigned Target>
unsigned NFS_STDCALL CallWithConstSecond(void* value) {
    return CodeAt<unsigned(void*, unsigned)>(Target)(value, Second);
}

// Stood up, given its vtable and one field set to a constant.
template <unsigned Ctor, auto Vtable, unsigned Field, unsigned Value>
void* NFS_THISCALL InitVtableField(void* self) {
    CodeAt<void NFS_THISCALL(void*)>(Ctor)(self);
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, Field) = Value;
    return self;
}

// The argument becomes the callee's `this`.
template <unsigned Target>
void NFS_STDCALL ForwardAsThis(void* self) {
    CodeAt<void NFS_THISCALL(void*)>(Target)(self);
}

template <unsigned Size, auto Global>
void AllocGlobal() {
    *reinterpret_cast<void**>(Global.Address()) = ::nfs::memory::HeapAlloc(Size, 0u);
}

// The extra word belongs to the enclosing record; the handle is its prefix.
void NFS_THISCALL __attribute__((naked, noipa))
ClearFieldThenReleaseHandle(attrib::CollectionHandle*) {
    asm volatile("movl $0, 0x14(%%ecx)\n\t"
                 "jmp %c0"
                 :: "i"(&attrib::HandleRelease) : "memory");
}

// One of two strings by a test nobody else makes.
template <unsigned Test, auto WhenTrue, auto WhenFalse>
const char* PickText() {
    return reinterpret_cast<const char*>(
        CodeAt<bool()>(Test)() ? WhenTrue.Address() : WhenFalse.Address());
}

template <unsigned Field, unsigned Target>
void NFS_THISCALL TailAtFieldOne(void* self, void* value) {
    CodeAt<void NFS_THISCALL(void*, void*)>(Target)(
        static_cast<unsigned char*>(self) + Field, value);
}

template <unsigned Field, unsigned Target>
void NFS_THISCALL TailFieldIfSet(void* self) {
    void* const value = At<void*>(self, Field);
    if (value != nullptr) {
        CodeAt<void NFS_THISCALL(void*)>(Target)(value);
    }
}

}  // namespace nfs::shape20

namespace {


NFS_BIND_CODE(0x0064a100, nfs::shape20::AnswerIs<0x6cbb40u, 2u>);
NFS_DIAGNOSTIC_CODE(0x0064a100, nfs::shape20::AnswerIs<0x6cbb40u, 2u>);

NFS_BIND_CODE(0x007a49a0, nfs::shape20::ForwardOneAt<0x575b10u>);
NFS_DIAGNOSTIC_CODE(0x007a49a0, nfs::shape20::ForwardOneAt<0x575b10u>);
NFS_BIND_CODE(0x007a49d0, nfs::shape20::ForwardOneAt<0x575b30u>);
NFS_DIAGNOSTIC_CODE(0x007a49d0, nfs::shape20::ForwardOneAt<0x575b30u>);
NFS_BIND_CODE(0x007a49f0, nfs::shape20::ForwardOneAt<0x575b50u>);
NFS_DIAGNOSTIC_CODE(0x007a49f0, nfs::shape20::ForwardOneAt<0x575b50u>);

NFS_BIND_CODE(0x0051a1d0, nfs::shape20::ForwardFieldSecond<0x10u, 0x515e90u>);
NFS_DIAGNOSTIC_CODE(0x0051a1d0, nfs::shape20::ForwardFieldSecond<0x10u, 0x515e90u>);

NFS_BIND_CODE(0x005aef90, nfs::shape20::ReleaseFieldIfSet<0x8u, 0x5aef40u>);
NFS_DIAGNOSTIC_CODE(0x005aef90, nfs::shape20::ReleaseFieldIfSet<0x8u, 0x5aef40u>);


NFS_BIND_CODE(0x00569c80, nfs::shape20::AllocGlobal<0x30u, NFS_COPY_LOCATION(bss_0091CF2C)>);
NFS_DIAGNOSTIC_CODE(0x00569c80, nfs::shape20::AllocGlobal<0x30u, NFS_COPY_LOCATION(bss_0091CF2C)>);
NFS_BIND_CODE(0x0056b0b0, nfs::shape20::AllocGlobal<0x2cu, NFS_COPY_LOCATION(bss_0091CF5C)>);
NFS_DIAGNOSTIC_CODE(0x0056b0b0, nfs::shape20::AllocGlobal<0x2cu, NFS_COPY_LOCATION(bss_0091CF5C)>);
NFS_BIND_CODE(0x0056b220, nfs::shape20::AllocGlobal<0x38u, NFS_COPY_LOCATION(bss_0091CF64)>);
NFS_DIAGNOSTIC_CODE(0x0056b220, nfs::shape20::AllocGlobal<0x38u, NFS_COPY_LOCATION(bss_0091CF64)>);


NFS_BIND_CODE(0x005705e0, nfs::shape20::PickText<0x4fb000u, NFS_COPY_LOCATION(rdata_0089F828), NFS_COPY_LOCATION(rdata_0089F828)>);
NFS_DIAGNOSTIC_CODE(0x005705e0, nfs::shape20::PickText<0x4fb000u, NFS_COPY_LOCATION(rdata_0089F828), NFS_COPY_LOCATION(rdata_0089F828)>);


}  // namespace
