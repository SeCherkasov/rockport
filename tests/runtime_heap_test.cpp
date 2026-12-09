#include "platform/heap.h"
#include <cassert>
#include <cstring>
#include <limits>
int main() {
    using namespace nfs::platform;
    void* h = CreateHeap(true);
    auto* p = static_cast<unsigned char*>(AllocateHeap(h, 8, 31));
    assert(p && reinterpret_cast<std::size_t>(p) % 16 == 0);
    for (int i = 0; i < 31; ++i) assert(p[i] == 0);
    std::memset(p, 0xab, 31);
    assert(HeapAllocationSize(h, p) == 31);
    assert(ResizeHeap(h, 16, p, 16) == p);
    assert(HeapAllocationSize(h, p) == 16);
    assert(!ResizeHeap(h, 16, p, 1024 * 1024));
    assert(HeapAllocationSize(h, p) == 16 && p[0] == 0xab);
    p = static_cast<unsigned char*>(ResizeHeap(h, 8, p, 4096));
    assert(p && p[0] == 0xab);
    for (int i = 16; i < 4096; ++i) assert(p[i] == 0);
    assert(!AllocateHeap(h, 0, std::numeric_limits<std::size_t>::max()));
    assert(!ResizeHeap(h, 0, p, std::numeric_limits<std::size_t>::max()));
    assert(HeapAllocationSize(h, p) == 4096);
    assert(FreeHeap(h, p) && FreeHeap(h, nullptr));
}
