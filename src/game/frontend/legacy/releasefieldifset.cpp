#include "core/hook.h"
#include "game/frontend/screens/movie_request_state.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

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

// One argument handed on unchanged; the callee takes it off the stack itself in
// neither case, so the wrapper is the one that carries the `ret 4`.
template <unsigned Target>
void NFS_STDCALL ForwardOneAt(void* value) {
    CodeAt<void(void*)>(Target)(value);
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

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x00526510, nfs::shape20::ForwardOneAt<0x7ec298u>);
NFS_DIAGNOSTIC_CODE(0x00526510, nfs::shape20::ForwardOneAt<0x7ec298u>);

NFS_BIND_CODE(0x00517230, nfs::shape20::CopyIntoBuffer<0x8f3750u, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x00517230, nfs::shape20::CopyIntoBuffer<0x8f3750u, 0x40u>);
NFS_BIND_CODE(0x005bc510, nfs::shape20::MapThenCall<0x5af1c0u, 0x5b8550u>);
NFS_DIAGNOSTIC_CODE(0x005bc510, nfs::shape20::MapThenCall<0x5af1c0u, 0x5b8550u>);
NFS_BIND_CODE(0x00517d20, nfs::shape20::CallWithConstSecond<0x9u, 0x660320u>);
NFS_DIAGNOSTIC_CODE(0x00517d20, nfs::shape20::CallWithConstSecond<0x9u, 0x660320u>);

}  // namespace
