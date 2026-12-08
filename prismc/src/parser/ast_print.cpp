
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

#include <parser/ast.hpp>

#include <filesystem>

namespace prismc {

namespace {

template <class... Ts>
struct overloaded : Ts... {
    using Ts::operator()...;
};
template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

std::string indent_str(int depth) {
    std::string pad(static_cast<size_t>(depth) * 2, ' ');
    return pad;
}

std::string get_type_name(const AST& ast, uint32_t typeID) {
    if (typeID < ast.structs.size()) {
        return ast.structs[typeID].identifier;
    }
    return "<unknown_type:" + std::to_string(typeID) + ">";
}

void print_expr(const AST& ast, const Expression& expr, int depth);
void print_body(const AST& ast, const Body& body, int depth);
void print_func(const AST& ast, const Func& func, int depth);

void print_call(const AST& ast, const CallNode& call, int depth) {
    std::cout << indent_str(depth) << "Call: " << call.callee << "\n";
    for (const auto& arg : call.arguments) {
        std::cout << indent_str(depth + 1) << "Arg";
        if (!arg.label.empty()) {
            std::cout << " [" << arg.label << "]";
        }
        std::cout << ":\n";
        print_expr(ast, arg.value, depth + 2);
    }
}

void print_expr(const AST& ast, const Expression& expr, int depth) {
    std::string pad = indent_str(depth);

    std::visit(overloaded{
                   [&](std::monostate) {
                       std::cout << pad << "<empty>\n";
                   },
                   [&](int8_t val) { std::cout << pad << "Int8(" << static_cast<int>(val) << ")\n"; },
                   [&](uint8_t val) { std::cout << pad << "UInt8(" << static_cast<unsigned int>(val) << ")\n"; },
                   [&](const std::string& val) { std::cout << pad << "String(\"" << val << "\")\n"; },
                   [&](bool val) { std::cout << pad << "Bool(" << (val ? "true" : "false") << ")\n"; },
                   [&](const std::shared_ptr<BinaryOpNode>& node) {
                       if (!node) {
                           std::cout << pad << "<null BinaryOp>\n";
                           return;
                       }
                       std::cout << pad << "BinaryOp (" << node->op << ")\n";
                       print_expr(ast, node->left, depth + 1);
                       print_expr(ast, node->right, depth + 1);
                   },
                   [&](const std::shared_ptr<VariableNode>& node) {
                       if (!node) {
                           std::cout << pad << "<null Variable>\n";
                           return;
                       }
                       std::cout << pad << "Var(" << node->identifier << ")\n";
                   },
                   [&](const std::shared_ptr<CallNode>& node) {
                       if (!node) {
                           std::cout << pad << "<null Call>\n";
                           return;
                       }
                       print_call(ast, *node, depth);
                   },
                   [&](auto val) {
                       std::cout << pad << "Literal(" << val << ")\n";
                   } },
               expr.value);
}

void print_stmt(const AST& ast, const Statement& stmt, int depth) {
    std::string pad = indent_str(depth);

    std::visit(overloaded{
                   [&](const std::vector<VarDeclNode>& decls) {
                       for (const auto& decl : decls) {
                           std::cout << pad << (decl.is_mutable ? "VarDecl (mut): " : "VarDecl (let): ")
                                     << decl.identifier << "\n";
                           if (!std::holds_alternative<std::monostate>(decl.initializer.value)) {
                               print_expr(ast, decl.initializer, depth + 1);
                           }
                       }
                   },
                   [&](const ReturnNode& ret) {
                       std::cout << pad << "Return\n";
                       if (!std::holds_alternative<std::monostate>(ret.expression.value)) {
                           print_expr(ast, ret.expression, depth + 1);
                       }
                   },
                   [&](const CallNode& call) {
                       print_call(ast, call, depth);
                   },
                   [&](const std::shared_ptr<Body>& sub_body) {
                       if (!sub_body) {
                           std::cout << pad << "<null Block>\n";
                           return;
                       }
                       std::cout << pad << "Block\n";
                       print_body(ast, *sub_body, depth + 1);
                   } },
               stmt.statement);
}

void print_body(const AST& ast, const Body& body, int depth) {
    for (const auto& stmt : body.statements) {
        print_stmt(ast, stmt, depth);
    }
}

void print_func(const AST& ast, const Func& func, int depth) {
    std::string pad = indent_str(depth);
    const auto& sig = func.signature;

    std::cout << pad << "Func ";
    if (sig.modifiers.test(Entry)) {
        std::cout << "[entry] ";
    }
    std::cout << sig.identifier << "(";

    for (size_t i = 0; i < sig.parameters.size(); ++i) {
        const auto& param = sig.parameters[i];
        if (!param.label.empty()) {
            std::cout << param.label << ": ";
        }
        std::cout << get_type_name(ast, param.typeID);
        if (i + 1 < sig.parameters.size()) {
            std::cout << ", ";
        }
    }

    std::cout << ") -> " << get_type_name(ast, sig.return_typeID) << "\n";
    print_body(ast, func.body, depth + 1);
}

void print_struct(const AST& ast, const Struct& struct_, int depth) {
    std::string pad = indent_str(depth);
    std::cout << pad << "Struct " << struct_.identifier << "\n";

    for (const auto& field : struct_.layout) {
        std::string pub = (field.publicity == Public) ? "public" : "private";
        std::cout << indent_str(depth + 1) << "Field [" << pub << "] "
                  << field.identifier << ": " << get_type_name(ast, field.typeID) << "\n";
    }

    for (const auto& method : struct_.methods) {
        print_func(ast, method, depth + 1);
    }
}

} // namespace

void AST::print() const {
    std::cout << "AST";
    if (path != nullptr) {
        std::cout << " (" << *path << ")";
    }
    std::cout << '\n';

    constexpr size_t builtin_count = 11;
    for (size_t i = builtin_count; i < structs.size(); ++i) {
        print_struct(*this, structs[i], 1);
    }

    for (const auto& func : funcs) {
        print_func(*this, func, 1);
    }
    std::cout << '\n';
}

} // namespace prismc