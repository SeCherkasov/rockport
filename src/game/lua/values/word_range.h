#pragma once
namespace nfs::lua {
class WordRange {
public:
    static unsigned** __attribute__((noipa)) Remove(unsigned** result, unsigned* first, unsigned* last,
                             const unsigned* value);
    // Output may overlap input or the live excluded-word cell.
    static unsigned** __attribute__((naked, noipa)) CopyExcluding(
        unsigned** result, const unsigned* first, const unsigned* last,
        unsigned* output, const unsigned* excluded);

private:
    struct CopyArguments;
    static unsigned** __attribute__((noipa)) CopyIncoming(CopyArguments*);
};
}  // namespace nfs::lua
