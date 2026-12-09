#pragma once
namespace nfs::runtime {
struct RuntimeMessageFrame;
struct RuntimeMessageArguments;
class RuntimeMessages final {
public:
    static void Banner();
    static void Write(int number);
private:
    static void WriteIncoming(volatile RuntimeMessageFrame& frame,
                              const volatile RuntimeMessageArguments& input);
};
} // namespace nfs::runtime
