#pragma once

#include "core/field.h"

namespace nfs::audio::shift {
using RawWord = unsigned __attribute__((may_alias));
using RawSignedWord = int __attribute__((may_alias));

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
volatile RawWord& Word(T& value) {
    return *reinterpret_cast<volatile RawWord*>(&value);
}

template <class T>
volatile RawSignedWord& SignedWord(T& value) {
    return *reinterpret_cast<volatile RawSignedWord*>(&value);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace nfs::audio::shift
