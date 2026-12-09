#pragma once

namespace nfs::file {
struct HuffmanTreeArguments;
struct HuffmanTreeWorkspace;

class HuffmanTreeBuilder {
public:
    static void Build(void* context);
    static void BuildIncoming(volatile HuffmanTreeArguments& incoming,
                              volatile HuffmanTreeWorkspace& workspace);
    static void AssignWidths(void* context, unsigned node, unsigned depth);
};
} // namespace nfs::file
