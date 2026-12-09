#pragma once
namespace nfs::runtime {
// Named character operations use the calling thread's locale. The process
// classification operation below instead reads the published process table.
// Classification returns the masked value, not a normalized bool; the accepted
// locale providers retain responsibility for EOF and multibyte codes.
class LocaleCharacters final {
public:
    // Uses the current process table, including its EOF slot. Out-of-range
    // codes report and may break, then still perform the native table read.
    static int ClassifyProcessCharacter(int character, int mask);
    static int ClassifyProcessStorage(int character, int mask)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static int ToLower(int character);
    static int ToUpper(int character);
    static int IsDigit(int character);
    static int IsWhitespace(int character);
    static int IsPrintable(int character);
private:
    static int ClassifyProcessIncoming(const volatile int* character, const volatile int* mask)
        __attribute__((noipa));
    static void* CurrentLocale();
    static int ClassifyIncoming(const volatile int* character, int mask);
    static int LowerIncoming(const volatile int* character);
    static int UpperIncoming(const volatile int* character);
};
} // namespace nfs::runtime
