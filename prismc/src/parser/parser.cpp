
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

#include <parser/parser.hpp>

namespace prismc {

std::expected<AST, uint16_t> Parser::parse(const std::vector<Token>& tokens, const std::string_view& code) {
    this->tokens = tokens;
    this->code = code;
    ast.path = tokens[0].location.path;

    uint16_t res = parse_declarations();
    if (res != err::Success) {
        return std::unexpected(res);
    }

    pos = 0;
    res = parse_bodies();
    if (res != err::Success) {
        return std::unexpected(res);
    }

    return ast;
}

uint16_t Parser::parse_declarations() {
    while (curr().is_not(TokenType::EoF)) {
        auto declaration_types = { TokenType::KwEntry, TokenType::KwFunc, TokenType::KwStruct };

        if (curr().is_one_of(declaration_types)) {
            if (curr().is(TokenType::KwStruct)) {
                ast.structs.emplace_back();
                uint16_t res = parse_struct_declaration();
                if (res != err::Success) {
                    return res;
                }
            } else {
                ast.funcs.emplace_back();
                uint16_t res = parse_function_declaration();
                if (res != err::Success) {
                    return res;
                }
            }
        } else {
            pos++;
        }
    }

    return err::Success;
}

uint16_t Parser::parse_function_declaration() {
    Func* func = &ast.funcs.back();

    if (curr().is(TokenType::KwEntry)) {
        func->signature.modifiers[Entry] = true;
        pos++;
    }

    if (curr().is_not(TokenType::KwFunc)) {
        return diag.log(err::SyntaxExpectedFuncKeyword, curr().location.as_string());
    }
    pos++;

    if (curr().is_not(TokenType::Identifier)) {
        return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
    }

    std::string identifier = curr().lexeme(code);
    pos++;

    if (curr().is(TokenType::Dot)) {
        pos++;

        if (curr().is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        uint32_t type_id = ast.find(identifier);
        if (type_id == UINT32_MAX) {
            return diag.log(err::SyntaxUndeclaredIdentifier, curr().location.as_string(), identifier);
        }

        std::string method_name = curr().lexeme(code);
        Struct& type = ast.structs[type_id];

        for (const auto& method : type.methods) {
            if (method.signature.identifier == method_name) {
                return diag.log(err::SyntaxRedifinition, curr().location.as_string(), "method", method_name);
            }
        }

        type.methods.emplace_back();

        Func* method = &type.methods.back();
        method->signature.modifiers = func->signature.modifiers;
        method->signature.identifier = std::move(method_name);

        ast.funcs.pop_back();
        func = method;

        pos++;
    } else {
        Signature signature = func->signature;
        signature.identifier = identifier;

        if (ast.exists(signature)) {
            return diag.log(err::SyntaxRedifinition, curr().location.as_string(), "function", identifier);
        }

        func->signature.identifier = std::move(identifier);
    }

    if (curr().is_not(TokenType::OpenParen)) {
        return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "(");
    }
    pos++;

    std::vector<Parameter> parameters;
    while (curr().is_not(TokenType::CloseParen)) {
        Parameter parameter;

        if (curr().is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        parameter.label = curr().lexeme(code);
        pos++;

        if (curr().is_not(TokenType::Colon)) {
            return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), ":");
        }
        pos++;

        if (curr().is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        parameter.typeID = ast.find(curr().lexeme(code));
        if (parameter.typeID == UINT32_MAX) {
            return diag.log(err::SyntaxUndeclaredIdentifier, curr().location.as_string(), curr().lexeme(code));
        }

        parameters.push_back(parameter);
        pos++;

        if (curr().is_not(TokenType::CloseParen) && curr().is_not(TokenType::Comma)) {
            return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), ",");
        }

        if (curr().is(TokenType::CloseParen)) {
            break;
        }
        pos++;
    }

    func->signature.parameters = parameters;
    pos++;

    if (curr().lexeme(code) == "->") {
        if (func->signature.modifiers.test(Entry)) {
            return diag.log(err::SyntaxCustomRetTypeForEntry, curr().location.as_string(), tokens[pos + 1].lexeme(code), func->signature.identifier);
        }

        pos++;

        if (curr().is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        func->signature.return_typeID = ast.find(curr().lexeme(code));
        if (func->signature.return_typeID == UINT32_MAX) {
            return diag.log(err::SyntaxUndeclaredIdentifier, curr().location.as_string(), curr().lexeme(code));
        }

        pos++;
    } else {
        if (func->signature.modifiers.test(Entry)) {
            func->signature.return_typeID = 3;
        } else {
            func->signature.return_typeID = 0;
        }
    }

    if (curr().is_not(TokenType::OpenBrace)) {
        return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "{");
    }

    body_tasks.push_back(BodyTask{ .func = func, .start_brace_pos = pos });

    int brace_depth = 0;
    while (curr().is_not(TokenType::EoF)) {
        if (curr().is(TokenType::OpenBrace)) {
            brace_depth++;
        } else if (curr().is(TokenType::CloseBrace)) {
            brace_depth--;
            if (brace_depth == 0) {
                pos++;
                break;
            }
        }
        pos++;
    }

    if (brace_depth != 0) {
        return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "}");
    }

    return err::Success;
}

uint16_t Parser::parse_struct_declaration() {
    Struct& struct_ = last_struct();

    pos++;

    if (curr().is_not(TokenType::Identifier)) {
        return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
    }

    if (ast.exists(curr().lexeme(code))) {
        return diag.log(err::SyntaxRedifinition, curr().location.as_string(), "struct", curr().lexeme(code));
    }
    struct_.identifier = curr().lexeme(code);

    pos++;

    if (curr().is_not(TokenType::OpenBrace)) {
        return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "{");
    }
    pos++;

    while (curr().is_not(TokenType::CloseBrace) && curr().is_not(TokenType::EoF)) {
        Publicity publicity = (curr().is(TokenType::KwPublic)) ? Public : Private;
        if (curr().is(TokenType::KwPublic) || curr().is(TokenType::KwPrivate)) {
            pos++;
        }

        if (curr().is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        std::string field_name = curr().lexeme(code);
        pos++;

        if (curr().is_not(TokenType::Colon)) {
            return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), ":");
        }
        pos++;

        if (curr().is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        uint32_t field_typeID = ast.find(curr().lexeme(code));
        if (field_typeID == UINT32_MAX) {
            return diag.log(err::SyntaxUndeclaredIdentifier, curr().location.as_string(), curr().lexeme(code));
        }

        struct_.layout.push_back(Field(publicity, std::move(field_name), field_typeID));
        pos++;

        if (curr().is_not(TokenType::NewLine) && curr().is_not(TokenType::Comma)) {
            return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), ",");
        }
        pos++;

        while (curr().is(TokenType::NewLine)) {
            pos++;
        }

        if (curr().is(TokenType::CloseBrace)) {
            break;
        }
    }

    if (curr().is_not(TokenType::CloseBrace)) {
        return diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "}");
    }
    pos++;

    return err::Success;
}

} // namespace prismc