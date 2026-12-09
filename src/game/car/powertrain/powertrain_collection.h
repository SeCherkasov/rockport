#pragma once
namespace nfs::car {
// Live process handle. The pointed-to records retain their file layout.
struct PowertrainCollection {
    void* unknown_00;
    void* collection;
    const void* base;
    unsigned unknown_0c;
    unsigned short flags;
    unsigned short cursor_count;
};
}
