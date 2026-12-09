#include "game/input/library/input_library_memory.h"
#include "game/memory/pools/platform_block_transfers.h"

#include "core/original.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

void* volatile& Registration() {
    static constinit void* volatile sink = nullptr;
    return sink;
}

void* Table(void* sink) {
    return *static_cast<void* volatile*>(sink);
}

template <class Fn>
Fn* Callback(void* table, unsigned offset) {
    const unsigned address = reinterpret_cast<unsigned>(table) + offset;
    return *reinterpret_cast<Fn* volatile*>(address);
}

using ReleaseCallback = void NFS_THISCALL(void*);
using InstallCallback = unsigned NFS_THISCALL(void*);
using SubmitCallback = unsigned NFS_THISCALL(void*, unsigned, InputMemoryParameter*);
using FreeCallback = unsigned NFS_THISCALL(void*, void*, unsigned);

}  // namespace

void* InputLibraryMemory::Current() {
    return Registration();
}

void InputLibraryMemory::Release() {
    void* const sink = Current();
    if (sink != nullptr) {
        Callback<ReleaseCallback>(Table(sink), 0x0c)(sink);
        Registration() = nullptr;
    }
}

unsigned InputLibraryMemory::InstallRaw(void* const& argument) {
    Release();
    void* const sink = static_cast<void* const volatile&>(argument);
    Registration() = sink;
    return Callback<InstallCallback>(Table(sink), 8)(sink);
}

void InputLibraryMemory::Install(void* sink) {
    InstallRaw(sink);
}

unsigned InputLibraryMemory::SubmitRaw(
    const unsigned& first, const unsigned& bytes, const unsigned& third,
    const unsigned& fourth, const unsigned& fifth) {
    const unsigned fifthValue = static_cast<const volatile unsigned&>(fifth);
    void* const sink = Current();
    const unsigned fourthValue = static_cast<const volatile unsigned&>(fourth);
    const unsigned thirdValue = static_cast<const volatile unsigned&>(third);
    const unsigned firstValue = static_cast<const volatile unsigned&>(first);
    InputMemoryParameter last{1u, firstValue, nullptr};
    InputMemoryParameter two{2u, thirdValue, &last};
    InputMemoryParameter three{3u, fourthValue, &two};
    InputMemoryParameter head{4u, fifthValue, &three};
    const unsigned byteCount = static_cast<const volatile unsigned&>(bytes);
    void* const table = Table(sink);
    return Callback<SubmitCallback>(table, 0)(sink, byteCount, &head);
}

void* InputLibraryMemory::Submit(const InputMemoryRequest& request) {
    return reinterpret_cast<void*>(SubmitRaw(request.unk_00, request.bytes,
                                            request.unk_08, request.flags,
                                            request.unk_10));
}

void* InputLibraryMemory::Allocate(unsigned bytes) {
    return Submit(InputMemoryRequest{0u, bytes, 0u, 0u, 0u});
}

void* InputLibraryMemory::AllocateArray(unsigned bytes) {
    return Submit(InputMemoryRequest{0u, bytes, 0u, 4u, 0u});
}

unsigned InputLibraryMemory::FreeRaw(void* const& argument) {
    void* const sink = Current();
    void* const table = Table(sink);
    void* const block = static_cast<void* const volatile&>(argument);
    return Callback<FreeCallback>(table, 4)(sink, block, 0u);
}

unsigned InputLibraryMemory::FreeSizedRaw(void* const& argument,
                                         const unsigned& sizeArgument) {
    const unsigned bytes = static_cast<const volatile unsigned&>(sizeArgument);
    void* const sink = Current();
    void* const block = static_cast<void* const volatile&>(argument);
    void* const table = Table(sink);
    return Callback<FreeCallback>(table, 4)(sink, block, bytes);
}

void InputLibraryMemory::Free(void* block) {
    FreeRaw(block);
}

void InputLibraryMemory::FreeSized(void* block, unsigned bytes) {
    FreeSizedRaw(block, bytes);
}

__attribute__((naked, noipa))
void* InputLibraryMemory::FillRaw(void*, int, unsigned) {
    asm volatile("jmp %P[fill]" : :
                 [fill] "i"(&nfs::memory::PlatformBlockTransfers::Fill) : "memory");
}

void InputLibraryMemory::Fill(void* block, int value, unsigned bytes) {
    FillRaw(block, value, bytes);
}

void InputLibraryMemory::Zero(void* block, unsigned bytes) {
    FillRaw(block, 0, bytes);
}

}  // namespace nfs::input
