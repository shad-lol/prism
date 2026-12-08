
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

#include <global.hpp>

#include <parser/ast.hpp>

namespace prismc {

	[[nodiscard]] bool AST::exists(const Signature& signature) {
        return std::ranges::contains(funcs, signature, &Func::signature);
    }

    [[nodiscard]] bool AST::exists(const std::string& type_name) {
        return std::ranges::contains(structs, type_name, &Struct::identifier);
    }

    [[nodiscard]] Func& AST::find(const Signature& signature) {
        auto exists = std::ranges::find(funcs, signature, &Func::signature);
        return (exists != funcs.end()) ? *exists : funcs[0];
    }

    [[nodiscard]] uint32_t AST::find(std::string_view type_name) {
        auto exists = std::ranges::find(structs, type_name, &Struct::identifier);
        return (exists != structs.end()) ? static_cast<uint32_t>(std::ranges::distance(structs.begin(), exists)) : UINT32_MAX;
    }

}