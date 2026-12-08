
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

uint16_t Parser::parse_bodies() {
    for (const auto& task : body_tasks) {
        pos = task.start_brace_pos;
        auto res = parse_body();
        if (!res) {
            return res.error();
        }
        task.func->body = std::move(*res);
    }

    return err::Success;
}

std::expected<Body, uint16_t> Parser::parse_body() {
    if (curr().is_not(TokenType::OpenBrace)) {
        return std::unexpected(diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "{"));
    }
    pos++;

    Body body;

    while (curr().is_not(TokenType::CloseBrace) && curr().is_not(TokenType::EoF)) {
        if (curr().is(TokenType::NewLine)) {
            pos++;
            continue;
        }

        auto res = parse_statement();
        if (!res) {
            return std::unexpected(res.error());
        }

        body.statements.push_back(std::move(*res));
    }

    if (curr().is_not(TokenType::CloseBrace)) {
        return std::unexpected(diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "}"));
    }
    pos++;

    return body;
}

std::expected<Statement, uint16_t> Parser::parse_statement() {
    switch (curr().type) {
    case TokenType::KwReturn: {
        pos++;

        if (curr().is(TokenType::NewLine)) {
            pos++;
            return Statement{ ReturnNode{ Expression{} } };
        }

        auto res = parse_expression();
        if (!res) {
            return std::unexpected(res.error());
        }

        if (curr().is_not(TokenType::NewLine)) {
            return std::unexpected(diag.log(err::SyntaxExpectedEndOfLine, curr().location.as_string()));
        }
        pos++;

        return Statement{ ReturnNode{ std::move(*res) } };
    }

    case TokenType::KwLet:
    case TokenType::KwVar: {
        bool is_mutable = (curr().type != TokenType::KwLet);

        pos++;

        std::vector<VarDeclNode> variables;
        while (curr().is_not(TokenType::NewLine)) {
            if (curr().is_not(TokenType::Identifier)) {
                return std::unexpected(diag.log(err::SyntaxExpectedIdentifier, curr().location.as_string()));
            }

            std::string identifier = curr().lexeme(code);
            pos++;

            if (curr().lexeme(code) != "=") {
                return std::unexpected(diag.log(err::SyntaxExpectedToken, curr().location.as_string(), "="));
            }
            pos++;

            auto res = parse_expression();
            if (!res) {
                return std::unexpected(res.error());
            }

            variables.push_back(VarDeclNode{
                .identifier = std::move(identifier),
                .initializer = std::move(*res),
                .is_mutable = is_mutable });

            if (curr().is_not(TokenType::NewLine) && curr().is_not(TokenType::Comma)) {
                return std::unexpected(diag.log(err::SyntaxExpectedToken, curr().location.as_string(), ","));
            }

            if (curr().is(TokenType::Comma)) {
                pos++;
            }
        }

        if (curr().is_not(TokenType::NewLine)) {
            return std::unexpected(diag.log(err::SyntaxExpectedEndOfLine, curr().location.as_string()));
        }
        pos++;

        return Statement{ variables };
    }

    case TokenType::Identifier: {
        auto expr_res = parse_expression();
        if (!expr_res) {
            return std::unexpected(expr_res.error());
        }

        if (curr().is_not(TokenType::NewLine)) {
            return std::unexpected(diag.log(err::SyntaxExpectedEndOfLine, curr().location.as_string()));
        }
        pos++;

        if (std::holds_alternative<std::shared_ptr<CallNode>>(expr_res->value)) {
            auto call_ptr = std::get<std::shared_ptr<CallNode>>(expr_res->value);
            return Statement{ *call_ptr };
        }

        return std::unexpected(diag.log(err::SyntaxExpectedStatement, curr().location.as_string()));
    }

    default:
        return std::unexpected(diag.log(err::SyntaxExpectedStatement, curr().location.as_string()));
    }
}

} // namespace prismc