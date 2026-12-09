#pragma once

namespace nfs::car {

template <class State>
inline volatile State& ReadCurrentBodyState(State** const& holder) {
    State* const volatile* const captured =
        static_cast<State** const volatile&>(holder);
    return **captured;
}

struct BodyVectorWords {
    unsigned middle;
    unsigned last;
};

inline BodyVectorWords CopyBodyVectorWords(volatile void* destination,
                                           const volatile void* source) {
    // These copies may overlap. Each native read precedes its matching write;
    // the entries can publish the middle word, last word, or output pointer.
    using Word = unsigned __attribute__((may_alias));
    static_assert(sizeof(Word) == sizeof(float));
    auto* const output = static_cast<volatile Word*>(destination);
    const auto* const input = static_cast<const volatile Word*>(source);
    output[0] = input[0];
    const unsigned middle = input[1];
    output[1] = middle;
    const unsigned last = input[2];
    output[2] = last;
    return {middle, last};
}

inline unsigned WriteBodyVectorWords(volatile float (&destination)[3],
                                    const unsigned* source) {
    return CopyBodyVectorWords(destination, source).middle;
}

}  // namespace nfs::car
