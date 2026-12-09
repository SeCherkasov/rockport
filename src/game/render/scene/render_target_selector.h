#pragma once

namespace nfs::render {

class RenderTargetSelector final {
public:
    static long Select(void* view, int clear);
    static long SelectByIndex(unsigned index, int clear);

private:
    struct SelectArguments;
    friend struct RenderTargetSelectorEntries;
    static long SelectBorrowed(SelectArguments& arguments);
    static long SelectIndexedBorrowed(SelectArguments& arguments);
    static void Clear(void* view);
};

}  // namespace nfs::render
