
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

    return ast;
}

uint16_t Parser::parse_declarations() {
    while (curr().is_not(TokenType::EoF)) {
        if (curr().is(TokenType::KwStruct)) {
            ast.structs.emplace_back();
            uint16_t res = parse_struct_declaration();
            if (res != err::Success) {
                return res;
            }
        } else if (curr().is_one_of({ TokenType::KwEntry, TokenType::KwFunc })) {
            uint16_t res = parse_function_declaration();
            if (res != err::Success) {
                return res;
            }
        } else {
            pos++;
        }
    }

    return err::Success;
}

uint16_t Parser::parse_function_declaration() {
    Signature signature;

    if (curr().is(TokenType::KwEntry)) {
        signature.modifiers[Entry] = true;
        pos++;
    }

    if (curr().is_not(TokenType::KwFunc)) {
        return diag.log(err::SyntaxExpectedFuncKeyword, curr().location.as_string());
    }
    pos++;

    if (curr().is_not(TokenType::Identifier)) {
        return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
    }

    std::string first_identifier = curr().lexeme(code);
    pos++;

    bool is_method = false;
    uint32_t type_id = UINT32_MAX;

    if (curr().is(TokenType::Dot)) {
        is_method = true;
        pos++;

        if (curr().is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        type_id = ast.find(first_identifier);
        if (type_id == UINT32_MAX) {
            return diag.log(err::SyntaxUndeclaredIdentifier, curr().location.as_string(), first_identifier);
        }

        std::string method_name = curr().lexeme(code);
        const Struct& owner_struct = ast.structs[type_id];

        for (const auto& method : owner_struct.methods) {
            if (method.signature.identifier == method_name) {
                return diag.log(err::SyntaxRedifinition, curr().location.as_string(), "method", method_name);
            }
        }

        signature.identifier = std::move(method_name);
        pos++;
    } else {
        signature.identifier = std::move(first_identifier);
        if (ast.exists(signature)) {
            return diag.log(err::SyntaxRedifinition, curr().location.as_string(), "function", signature.identifier);
        }
    }

    auto params_res = parse_parameters();
    if (!params_res) {
        return params_res.error();
    }
    signature.parameters = std::move(*params_res);

    if (curr().lexeme(code) == "->") {
        if (pos + 1 >= tokens.size() || tokens[pos + 1].is(TokenType::EoF) || tokens[pos + 1].is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        if (signature.modifiers.test(Entry)) {
            return diag.log(err::SyntaxCustomRetTypeForEntry, curr().location.as_string(), tokens[pos + 1].lexeme(code), signature.identifier);
        }

        pos++;

        if (curr().is_not(TokenType::Identifier)) {
            return diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string());
        }

        std::string ret_type_name = curr().lexeme(code);
        signature.return_typeID = ast.find(ret_type_name);
        if (signature.return_typeID == UINT32_MAX) {
            return diag.log(err::SyntaxUndeclaredIdentifier, curr().location.as_string(), ret_type_name);
        }

        pos++;
    } else {
        signature.return_typeID = signature.modifiers.test(Entry) ? 3 : 0;
    }

    auto body_res = parse_body();
    if (!body_res) {
        return body_res.error();
    }

    Func func;
    func.signature = std::move(signature);
    func.body = std::move(*body_res);

    if (is_method) {
        ast.structs[type_id].methods.push_back(std::move(func));
    } else {
        ast.funcs.push_back(std::move(func));
    }

    return err::Success;
}

std::expected<std::vector<Parameter>, uint16_t> Parser::parse_parameters() {
    if (curr().is_not(TokenType::OpenParen)) {
        return std::unexpected(diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "("));
    }
    pos++;

    std::vector<Parameter> parameters;
    while (curr().is_not(TokenType::CloseParen)) {
        if (curr().is_not(TokenType::Identifier)) {
            return std::unexpected(diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string()));
        }

        Parameter parameter;
        parameter.label = curr().lexeme(code);
        pos++;

        if (curr().is_not(TokenType::Colon)) {
            return std::unexpected(diag.log(err::SyntaxExpectedToken, curr().location.as_string(), ":"));
        }
        pos++;

        if (curr().is_not(TokenType::Identifier)) {
            return std::unexpected(diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string()));
        }

        std::string type_name = curr().lexeme(code);
        parameter.typeID = ast.find(type_name);
        if (parameter.typeID == UINT32_MAX) {
            return std::unexpected(diag.log(err::SyntaxUndeclaredIdentifier, curr().location.as_string(), type_name));
        }

        parameters.push_back(std::move(parameter));
        pos++;

        if (curr().is(TokenType::CloseParen)) {
            break;
        }
        if (curr().is_not(TokenType::Comma)) {
            return std::unexpected(diag.log(err::SyntaxExpectedToken, curr().location.as_string(), ","));
        }
        pos++;
    }

    pos++;
    return parameters;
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