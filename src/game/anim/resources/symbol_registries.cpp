#include "game/anim/resources/symbol_registries.h"

namespace nfs::anim {
void AnimationSymbolTables::Remove(const char* name) {
    first.Remove(name);
    second.Remove(name);
}
char* AnimationSymbolTables::Add(const char* name, unsigned firstValue, unsigned secondValue) {
    const volatile unsigned words[3] = {reinterpret_cast<unsigned>(name), firstValue, secondValue};
    return AddArguments(words);
}
char* AnimationSymbolTables::AddArguments(const volatile unsigned* words) {
    const unsigned firstValue = words[1];
    const char* const name = reinterpret_cast<const char*>(words[0]);
    first.Add(name, firstValue);
    const unsigned secondValue = words[2];
    return second.Add(name, secondValue);
}
unsigned AnimationSymbolTables::Find(const char* name) {
    volatile unsigned word = reinterpret_cast<unsigned>(name);
    return FindArgument(word);
}
unsigned AnimationSymbolTables::FindArgument(volatile unsigned& word) {
    const char* const name = reinterpret_cast<const char*>(word);
    auto* const found = reinterpret_cast<volatile unsigned char*>(&word);
    const unsigned value = first.Find(name, const_cast<unsigned char*>(found));
    return *found != 0 ? value : 0;
}
unsigned AnimationSymbolTables::FindSecond(const char* name) {
    volatile unsigned word = reinterpret_cast<unsigned>(name);
    return FindSecondArgument(word);
}
unsigned AnimationSymbolTables::FindSecondArgument(volatile unsigned& word) {
    const char* const name = reinterpret_cast<const char*>(word);
    auto* const found = reinterpret_cast<volatile unsigned char*>(&word);
    const unsigned value = second.Find(name, const_cast<unsigned char*>(found));
    return *found != 0 ? value : 0;
}
void AnimationSymbolTables::Clear() {
    first.Clear();
    second.Clear();
}
void AnimationSymbols::Destroy() {
    GlobalRegistry().Destroy();
}
char* AnimationSymbols::Add(const char* name, unsigned value) {
    return GlobalRegistry().Add(name, value);
}
unsigned AnimationSymbols::Find(const char* name, unsigned char* found) {
    return GlobalRegistry().Find(name, found);
}
}  // namespace nfs::anim
