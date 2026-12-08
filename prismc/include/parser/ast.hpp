
/*   Copyright 2026 Prism Compiler Authors
 *
 *   Licensed under the Apache License, Version 2.0 (the "License");
 *   you may not use this file except in compliance with the License.
 *   You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 *   Unless required by applicable law or agreed to in writing, software
 *   distributed under the License is distributed on an "AS IS" BASIS,
 *   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *   See the License for the specific language governing permissions and
 *   limitations under the License.
 */

#pragma once

#include <global.hpp>

#include <identity/definitions.hpp>

#include <expected>
#include <unordered_set>

namespace prismc {

inline constexpr Struct Void = { .identifier = "Void", .layout = {}, .methods = {} };

inline constexpr Struct Int8 = { .identifier = "Int8", .layout = {}, .methods = {} };
inline constexpr Struct Int16 = { .identifier = "Int16", .layout = {}, .methods = {} };
inline constexpr Struct Int32 = { .identifier = "Int32", .layout = {}, .methods = {} };
inline constexpr Struct Int64 = { .identifier = "Int64", .layout = {}, .methods = {} };

inline constexpr Struct UInt8 = { .identifier = "UInt8", .layout = {}, .methods = {} };
inline constexpr Struct UInt16 = { .identifier = "UInt16", .layout = {}, .methods = {} };
inline constexpr Struct UInt32 = { .identifier = "UInt32", .layout = {}, .methods = {} };
inline constexpr Struct UInt64 = { .identifier = "UInt64", .layout = {}, .methods = {} };

inline constexpr Struct Float32 = { .identifier = "Float32", .layout = {}, .methods = {} };
inline constexpr Struct Float64 = { .identifier = "Float64", .layout = {}, .methods = {} };

struct AST {
    const std::filesystem::path* path = nullptr;

    std::vector<Func> funcs;
    // clang-format off
	std::vector<Struct> structs = {
		Void,
		Int8, Int16, Int32, Int64,
		UInt8, UInt16, UInt32, UInt64,
		Float32, Float64
	};

	std::unordered_map<std::string, uint8_t> infix_precedences = {
		{"||", 1}, {"&&", 2},
		{"==", 3}, {"!=", 3},
		{"<",  4}, {"<=", 4}, {">",  4}, {">=", 4},
		{"+",  5}, {"-",  5},
		{"*",  6}, {"/",  6}, {"%",  6}
	};

	std::unordered_set<std::string> prefix_operators = {
		"-", "!", "√"
	};
    // clang-format on

    [[nodiscard]] bool exists(const Signature& signature);
    [[nodiscard]] bool exists(const std::string& type_name);
    [[nodiscard]] Func& find(const Signature& signature);
    [[nodiscard]] uint32_t find(std::string_view type_name);

	PRISMC_API void print() const;
};

} // namespace prismc