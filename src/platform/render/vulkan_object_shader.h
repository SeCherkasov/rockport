#pragma once

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <map>
#include <set>
#include <span>
#include <utility>
#include <vector>

namespace nfs::platform::render::gpu::detail {

// Every instance reads its own material block; other inputs must be identical.
// The original four-vec4 recipe is retained verbatim. Larger authored blocks
// are wrapped without changing their member layout or floating-point code.
inline bool MakeVulkanObjectShaderImpl(std::span<const std::uint32_t> code, bool vertex,
                                      std::vector<std::uint32_t>& out,
                                      unsigned inputUniformBytes, unsigned& objectBytes,
                                      bool allowBlocks, unsigned objectStride,
                                      bool preferLegacy = false, bool* zeroCopy = nullptr,
                                      unsigned objectBankBytes = 4096) {
    out.clear();
    objectBytes = 0;
    if (zeroCopy) *zeroCopy = false;
    using Word = std::uint32_t;
    if (!vertex || code.size() < 5 || code[0] != 0x07230203 ||
        code[1] < 0x00010000 || code[1] > 0x00010600 || !code[3] ||
        code[3] > 1000000 || code[4] || code.size() > 1000000) return false;
    struct Instruction { std::size_t at; unsigned size, op; };
    std::vector<Instruction> instructions;
    struct Type { unsigned opcode; std::vector<Word> operands; };
    std::map<Word, Type> types;
    std::map<Word, std::pair<Word, Word>> constants;
    std::map<Word, Word> variableTypes, variableStorage, valueTypes, bindings, sets, strides;
    std::map<std::pair<Word, Word>, Word> offsets;
    std::set<Word> blocks, zeroOffsets, imports, aligned;
    std::size_t entry = 0, annotation = 0, function = 0;
    unsigned entryCount = 0;
    Word entryFunction = 0, currentFunction = 0;
    std::map<std::size_t, Word> functionAt;
    std::map<Word, std::vector<Instruction>> functions;
    bool inFunction = false;
    const auto stringIs = [](const Word* words, unsigned count, const char* text) {
        const auto* bytes = reinterpret_cast<const unsigned char*>(words);
        for (unsigned i = 0; i < count * 4; ++i) {
            if (bytes[i] != static_cast<unsigned char>(*text)) return false;
            if (!*text) return true;
            ++text;
        }
        return false;
    };
    for (std::size_t p = 5; p < code.size();) {
        const unsigned n = code[p] >> 16, op = code[p] & 65535;
        if (!n || n > code.size() - p) return false;
        const auto* a = code.data() + p;
        instructions.push_back({p, n, op});
        // Native modules need only Shader capability and pure GLSL.std.450.
        if (op == 17 && (n != 2 || a[1] != 1)) return false;
        if (op == 10 || op == 73 || op == 74 || op == 75) return false;
        if (op == 11) {
            if (n < 3 || !stringIs(a + 2, n - 2, "GLSL.std.450")) return false;
            imports.insert(a[1]);
        }
        if (op == 12 && (n < 5 || !imports.contains(a[3]) || a[4] == 35 || a[4] == 51))
            return false; // Modf/Frexp pointer-output forms are not pure loads.
        if (op == 14 && (n != 3 || a[1] != 0 || a[2] != 1)) return false;
        if (op == 15) {
            if (n < 5 || a[1] != 0 || ++entryCount != 1) return false;
            bool terminated = false;
            for (unsigned i = 3; i < n; ++i)
                for (unsigned b = 0; b < 4; ++b)
                    if (((a[i] >> (b * 8)) & 255) == 0) terminated = true;
            if (!terminated) return false;
            entry = p;
            entryFunction = a[2];
        }
        if (op == 71) {
            if (n < 3) return false;
            if (a[2] == 11 && n == 4 &&
                (a[3] == 43 || a[3] == 4424 || a[3] == 4425 || a[3] == 4426)) return false;
            if (a[2] == 33 && n == 4) bindings[a[1]] = a[3];
            if (a[2] == 34 && n == 4) sets[a[1]] = a[3];
            if (a[2] == 6 && n == 4) strides[a[1]] = a[3];
            if (a[2] == 2 && n == 3) blocks.insert(a[1]);
            if (a[2] == 44 || a[2] == 46) aligned.insert(a[1]);
        }
        if (op == 72 && n >= 4 && (a[3] == 44 || a[3] == 46)) aligned.insert(a[1]);
        if (op == 72 && n >= 4 && a[3] == 11 && n == 5 &&
            (a[4] == 43 || a[4] == 4424 || a[4] == 4425 || a[4] == 4426)) return false;
        if (op == 72 && n == 5 && a[2] == 0 && a[3] == 35 && a[4] == 0)
            zeroOffsets.insert(a[1]);
        if (op == 72 && n == 5 && a[3] == 35) {
            if (!offsets.emplace(std::pair{a[1], a[2]}, a[4]).second) return false;
        }
        if (op >= 19 && op <= 33) {
            if (n < 2 || !a[1] || a[1] >= code[3]) return false;
            if (!annotation) annotation = p;
            auto operands = std::vector<Word>(a + 1, a + n);
            // opcodeOf historically finds the first declaration, while the
            // operand table retains the last one, even for duplicate IDs.
            auto type = types.try_emplace(a[1], Type{op, {}}).first;
            type->second.operands = std::move(operands);
        }
        if (op == 43 && n == 4) constants[a[2]] = {a[1], a[3]};
        if (op == 59) {
            if (n != 4) return false;
            variableTypes[a[2]] = a[1];
            variableStorage[a[2]] = a[3];
        }
        if (op == 54) { if (inFunction || n != 5) return false; inFunction = true; currentFunction = a[2]; if (!function) function = p; }
        if (inFunction) { functionAt[p] = currentFunction; functions[currentFunction].push_back({p,n,op}); }
        if (op == 56) { if (!inFunction || n != 1) return false; inFunction = false; }
        // Reject memory/image/atomic/barrier side effects and unknown core ops.
        const bool known = op <= 8 || op == 11 || op == 12 || (op >= 14 && op <= 17) ||
            (op >= 19 && op <= 24) || op == 28 || op == 30 || op == 32 || op == 33 ||
            (op >= 41 && op <= 44) || op == 46 || (op >= 54 && op <= 57) ||
            op == 59 || op == 61 || op == 62 || op == 65 || op == 66 || op == 71 || op == 72 ||
            (op >= 77 && op <= 98) || (op >= 100 && op <= 116) || op == 124 ||
            (op >= 126 && op <= 215) || (op >= 245 && op <= 251) || (op >= 253 && op <= 255);
        if (!known) return false;
        // Retain the declared type of integer arithmetic used by wrapped
        // array/vector indices; their operations and operands are not rewritten.
        if (op == 59 || op == 61 || op == 65 || op == 66 || op == 83 || op == 245 || op == 55 || op == 57 ||
            op == 128 || op == 132 || op == 135 || op == 139)
            if (n >= 3) valueTypes[a[2]] = a[1];
        p += n;
    }
    if (inFunction || entryCount != 1 || !annotation || !function || annotation >= function) return false;
    const auto typeIs = [&](Word id, std::initializer_list<Word> tail) {
        const auto it = types.find(id);
        return it != types.end() && it->second.operands.size() == tail.size() + 1 &&
            std::equal(tail.begin(), tail.end(), it->second.operands.begin() + 1);
    };
    const auto integer = [&](Word id) {
        const auto it = types.find(id);
        return it != types.end() && it->second.operands.size() == 3 &&
            (typeIs(id, {32, 0}) || typeIs(id, {32, 1}));
    };
    const auto opcodeOf = [&](Word type) {
        const auto it = types.find(type);
        return it == types.end() ? 0u : it->second.opcode;
    };
    const auto vector4 = [&](Word type) {
        const auto v = types.find(type);
        return v != types.end() && opcodeOf(type) == 23 && v->second.operands.size() == 3 &&
            v->second.operands[2] == 4 && opcodeOf(v->second.operands[1]) == 22 && typeIs(v->second.operands[1], {32});
    };
    Word bank = 0, vec4 = 0, scalar = 0, materialArray = 0, lengthType = 0;
    Word materialStructure = 0;
    bool wrapped = false;
    for (const auto& [id, binding] : bindings) if (binding == 0) {
        if (bank || !variableTypes.contains(id) || (sets.contains(id) && sets[id] != 0)) return false;
        const auto pointer = types.find(variableTypes[id]);
        if (pointer == types.end() || pointer->second.operands.size() != 3 || pointer->second.operands[1] != 2) return false;
        const Word structure = pointer->second.operands[2];
        const auto s = types.find(structure);
        if (s == types.end() || opcodeOf(structure) != 30 || s->second.operands.size() < 2 || !blocks.contains(structure)) return false;
        const Word array = s->second.operands[1];
        const auto t = types.find(array);
        const bool original = s->second.operands.size() == 2 && zeroOffsets.contains(structure) &&
            t != types.end() && opcodeOf(array) == 28 && t->second.operands.size() == 3 &&
            strides.contains(array) && strides[array] == 16 && constants.contains(t->second.operands[2]) &&
            constants[t->second.operands[2]].second == 4 && vector4(t->second.operands[1]);
        if (!original) {
            if (!allowBlocks || !inputUniformBytes || inputUniformBytes > 2048 || inputUniformBytes % 16 ||
                objectStride < inputUniformBytes || objectStride > 2048 || objectStride % 16 ||
                objectBankBytes < 4096 || objectBankBytes > 65536 || objectBankBytes % 16 ||
                opcodeOf(variableTypes[id]) != 32 || variableStorage[id] != 2 ||
                aligned.contains(id) || aligned.contains(variableTypes[id]) || aligned.contains(structure)) return false;
            unsigned end = 0;
            for (unsigned member = 0; member + 1 < s->second.operands.size(); ++member) {
                const Word type = s->second.operands[member + 1];
                if (aligned.contains(type)) return false;
                unsigned bytes = 16;
                if (!vector4(type)) {
                    const auto a = types.find(type);
                    if (a == types.end() || opcodeOf(type) != 28 || a->second.operands.size() != 3 ||
                        !vector4(a->second.operands[1]) || !strides.contains(type) || strides[type] != 16 ||
                        !constants.contains(a->second.operands[2])) return false;
                    const auto length = constants[a->second.operands[2]];
                    if (!integer(length.first) || opcodeOf(length.first) != 21 ||
                        !length.second || length.second > 128) return false;
                    bytes *= length.second;
                }
                const auto offset = offsets.find({structure, member});
                if (offset == offsets.end() || offset->second % 16 || offset->second < end ||
                    offset->second > inputUniformBytes || bytes > inputUniformBytes - offset->second) return false;
                end = offset->second + bytes;
            }
            if (end != inputUniformBytes) return false;
            // Removing Block from the nested type must not change another
            // descriptor or an independently reused aggregate type.
            for (const auto& [other, type] : variableTypes)
                if (other != id && type == variableTypes[id]) return false;
            for (const auto& [type, description] : types) {
                if (type == variableTypes[id]) continue;
                const unsigned op = description.opcode;
                const auto& operands = description.operands;
                if ((op == 28 && operands.size() == 3 && operands[1] == structure) ||
                    (op == 32 && operands.size() == 3 && operands[2] == structure) ||
                    ((op == 30 || op == 33) &&
                     std::find(operands.begin() + 1, operands.end(), structure) != operands.end())) return false;
            }
            wrapped = true;
            materialStructure = structure;
            bank = id;
            continue;
        }
        if (allowBlocks && !preferLegacy && (inputUniformBytes != 64 || objectStride != 64)) return false;
        materialArray=array;lengthType=constants[t->second.operands[2]].first;
        vec4 = t->second.operands[1];
        const auto v = types.find(vec4);
        if (v == types.end() || v->second.operands.size() != 3 || v->second.operands[2] != 4) return false;
        scalar = v->second.operands[1];
        if (!typeIs(scalar, {32})) return false;
        // Check opcodes too: identical operand shapes are not type identities.
        if (opcodeOf(variableTypes[id]) != 32 || opcodeOf(structure) != 30 || opcodeOf(array) != 28 ||
            opcodeOf(vec4) != 23 || opcodeOf(scalar) != 22) return false;
        bank = id;
    }
    if (!bank) return false;
    std::map<Word, Word> accesses;
    std::set<Word> indexTypes;
    inFunction = false;
    for (const auto& i : instructions) {
        const auto* a = code.data() + i.at;
        if (i.op == 54) inFunction = true;
        if (i.op == 56) inFunction = false;
        if ((i.op == 65 || i.op == 66) && i.size >= 4 && a[3] == bank) {
            Word indexType = 0;
            if (wrapped) {
                if (!inFunction || i.size < 5 || i.size > 7 ||
                    aligned.contains(a[1]) || aligned.contains(a[2])) return false;
                Word target = materialStructure;
                for (unsigned operand = 4; operand < i.size; ++operand) {
                    const auto c = constants.find(a[operand]);
                    const bool constant = c != constants.end();
                    Word operandType = 0;
                    if (constant) operandType = c->second.first;
                    else {
                        const auto value = valueTypes.find(a[operand]);
                        if (value == valueTypes.end()) return false;
                        operandType = value->second;
                    }
                    if (!integer(operandType) || opcodeOf(operandType) != 21) return false;
                    if (!indexType) indexType = operandType;
                    const auto type = types.find(target);
                    if (type == types.end()) return false;
                    const Word index = constant ? c->second.second : 0;
                    if (opcodeOf(target) == 30) {
                        if (!constant || target != materialStructure || index >= type->second.operands.size() - 1) return false;
                        target = type->second.operands[index + 1];
                    } else if (opcodeOf(target) == 28) {
                        if (type->second.operands.size() != 3 || !constants.contains(type->second.operands[2]) ||
                            (constant && index >= constants[type->second.operands[2]].second)) return false;
                        target = type->second.operands[1];
                    } else if (vector4(target)) {
                        if (constant && index >= 4) return false;
                        target = type->second.operands[1];
                    } else return false;
                }
                // A pure whole-array load into a function temporary is safe:
                // the pointer itself must still be used only by OpLoad.
                if (!typeIs(a[1], {2, target}) || opcodeOf(a[1]) != 32) return false;
            } else {
                if (!inFunction || (i.size != 6 && i.size != 7) || !constants.contains(a[4]) ||
                    constants[a[4]].second != 0 || !integer(constants[a[4]].first) ||
                    (constants.contains(a[5]) && (constants[a[5]].second > 3 || !integer(constants[a[5]].first)))) return false;
                if(constants.contains(a[5])) indexType=constants[a[5]].first;
                else return false;
                if (i.size == 7 && (!constants.contains(a[6]) || constants[a[6]].second > 3 || !integer(constants[a[6]].first))) return false;
                if (!typeIs(a[1], {2, i.size == 7 ? scalar : vec4})) return false;
            }
            accesses[a[2]] = indexType;
            indexTypes.insert(indexType);
        }
        // OpExtInst's instruction number is a literal, not a resource ID.
        for (unsigned j = 1; inFunction && j < i.size; ++j) if (a[j] == bank && !(i.op == 12 && j == 4)) {
            const bool allowed = (i.op == 59 && j == 2) || (i.op == 5 && j == 1) ||
                (i.op == 71 && j == 1) || (i.op == 15 && j >= 5) ||
                ((i.op == 65 || i.op == 66) && j == 3);
            if (!allowed) return false;
        }
        if (i.op == 62) {
            if (i.size < 3 || !valueTypes.contains(a[1])) return false;
            const auto pointer = types.find(valueTypes[a[1]]);
            if (pointer == types.end() || pointer->second.operands.size() != 3 ||
                (pointer->second.operands[1] != 3 && pointer->second.operands[1] != 7)) return false;
        }
    }
    if (accesses.empty()) return false;
    inFunction=false;
    for (const auto& i : instructions) {
        const auto* a = code.data() + i.at;
        if(i.op==54)inFunction=true;
        if(i.op==56)inFunction=false;
        // A different instance stride cannot inherit stronger memory alignment
        // promises. Keep the legacy recipe, but reject unproved wrapped loads.
        if (wrapped && i.op == 61 && i.size >= 4 && accesses.contains(a[3]) && i.size != 4) return false;
        // The same literal must not alias a collected access-result ID.
        for (unsigned j = 1; inFunction && j < i.size; ++j) if (accesses.contains(a[j]) && !(i.op == 12 && j == 4)) {
            if (!(((i.op == 65 || i.op == 66) && j == 2) || (i.op == 61 && j == 3) ||
                  (i.op == 5 && j == 1))) return false;
        }
    }
    Word next = code[3];
    const Word indexType = *indexTypes.begin(), arrayLength = next++, inputPointer = next++, instance = next++;
    const Word objectArray = wrapped ? next++ : 0, outerBlock = wrapped ? next++ : 0;
    const Word bankPointer = wrapped ? next++ : 0, zero = wrapped ? next++ : 0;
    std::map<Word, Word> fours;
    if (!wrapped) for (const Word type : indexTypes) fours[type] = next++;
    std::vector<Word> result(code.begin(), code.begin() + 5);
    const auto emit = [&](unsigned op, std::initializer_list<Word> operands) {
        result.push_back((Word(operands.size() + 1) << 16) | op);
        result.insert(result.end(), operands.begin(), operands.end());
    };
    for (const auto& i : instructions) {
        const auto* a = code.data() + i.at;
        if (i.at == annotation) {
            emit(71, {instance, 11, 43});
            if (wrapped) {
                emit(71, {objectArray, 6, objectStride});
                emit(71, {outerBlock, 2});
                emit(72, {outerBlock, 0, 35, 0});
            }
        }
        if (wrapped && i.op == 71 && i.size == 3 && a[1] == materialStructure && a[2] == 2) continue;
        if (wrapped && i.op == 59 && a[2] == bank) continue;
        if(i.op==28 && a[1]==materialArray) {
            emit(43,{lengthType,arrayLength,256});
            emit(28,{materialArray,a[2],arrayLength});
            continue;
        }
        if (i.at == function) {
            if (wrapped) {
                emit(43, {indexType, arrayLength, objectBankBytes / objectStride});
                emit(28, {objectArray, materialStructure, arrayLength});
                emit(30, {outerBlock, objectArray});
                emit(32, {bankPointer, 2, outerBlock});
                emit(43, {indexType, zero, 0});
                emit(59, {bankPointer, bank, 2});
            }
            emit(32, {inputPointer, 1, indexType});
            for (const auto& [type, id] : fours) emit(43, {type, id, 4});
            emit(59, {inputPointer, instance, 1});
        }
        if ((i.op == 65 || i.op == 66) && accesses.contains(a[2])) {
            const Word type = accesses[a[2]], loaded = next++;
            emit(61, {indexType, loaded, instance});
            Word typed = loaded;
            if (type != indexType) { typed = next++; emit(124, {type, typed, loaded}); }
            if (wrapped) {
                result.push_back((Word(i.size + 2) << 16) | i.op);
                result.insert(result.end(), a + 1, a + 4);
                result.push_back(zero);
                result.push_back(typed);
                result.insert(result.end(), a + 4, a + i.size);
            } else {
                const Word multiplied = next++, added = next++;
                emit(132, {type, multiplied, typed, fours[type]});
                emit(128, {type, added, multiplied, a[5]});
                result.insert(result.end(), a, a + i.size);
                result[result.size() - i.size + 5] = added;
            }
        } else {
            result.insert(result.end(), a, a + i.size);
            if (i.at == entry) {
                if (i.size == 65535) return false;
                result[result.size() - i.size] += 1u << 16;
                result.push_back(instance);
            }
        }
    }
    result[3] = next;
    out.swap(result);
    objectBytes = wrapped ? objectStride : 64;
    if (zeroCopy) *zeroCopy = wrapped;
    return true;
}

enum class VulkanObjectShaderKind { None, Legacy, ZeroCopy };

// Match the production legacy-first attempt followed by an eligible wrapped
// attempt, sharing their immutable parse. A late legacy rejection cannot be
// rescued by the wrapped overload, whose legacy guards are only stricter.
inline VulkanObjectShaderKind SelectVulkanObjectShader(
        std::span<const std::uint32_t> code, bool vertex,
        std::vector<std::uint32_t>& out, unsigned inputUniformBytes,
        unsigned& objectBytes, unsigned objectStride, bool allowBlocks,
        unsigned objectBankBytes = 4096) {
    bool zeroCopy = false;
    if (!MakeVulkanObjectShaderImpl(code, vertex, out, inputUniformBytes,
                                   objectBytes, allowBlocks, objectStride, true, &zeroCopy, objectBankBytes))
        return VulkanObjectShaderKind::None;
    return zeroCopy ? VulkanObjectShaderKind::ZeroCopy : VulkanObjectShaderKind::Legacy;
}

// Compatibility entry point: preserve the original four-vec4 admission/output.
inline bool MakeVulkanObjectShader(std::span<const std::uint32_t> code, bool vertex,
                                   std::vector<std::uint32_t>& out) {
    unsigned objectBytes = 0;
    return MakeVulkanObjectShaderImpl(code, vertex, out, 64, objectBytes, false, 64);
}

// Failure leaves out empty and objectBytes zero. The caller owns each instance's
// exact original bytes and must split groups at floor(4096 / objectBytes).
inline bool MakeVulkanObjectShader(std::span<const std::uint32_t> code, bool vertex,
                                   std::vector<std::uint32_t>& out,
                                   unsigned inputUniformBytes, unsigned& objectBytes) {
    return MakeVulkanObjectShaderImpl(code, vertex, out, inputUniformBytes, objectBytes, true, inputUniformBytes);
}

// The original uniform slices may have padding between blocks. Their validated
// payload extent stays unchanged; only the outer instance array uses this stride.
inline bool MakeVulkanObjectShader(std::span<const std::uint32_t> code, bool vertex,
                                   std::vector<std::uint32_t>& out,
                                   unsigned inputUniformBytes, unsigned& objectBytes,
                                   unsigned objectStride) {
    return MakeVulkanObjectShaderImpl(code, vertex, out, inputUniformBytes, objectBytes, true, objectStride);
}

} // namespace nfs::platform::render::gpu::detail
