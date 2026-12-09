#pragma once

namespace nfs::file {
struct HuffmanCodeCostArguments;
class HuffmanCodeCost {
public:
    static int Evaluate(void* context, unsigned value, unsigned radix);
    // The third incoming word becomes the saved plain cost during recursion.
    static int EvaluateIncoming(volatile HuffmanCodeCostArguments& incoming);
};
} // namespace nfs::file
