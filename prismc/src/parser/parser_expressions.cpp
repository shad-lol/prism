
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

std::expected<Expression, uint16_t> Parser::parse_expression(uint8_t precedence) {
    auto left_res = parse_prefix();
    if (!left_res) {
        return std::unexpected(left_res.error());
    }

    Expression left = std::move(*left_res);

    auto res = get_current_op_precedence();
    if (!res) {
        return std::unexpected(res.error());
    }

    while (precedence < *res && curr().is_not(TokenType::EoF)) {
        std::string op = curr().lexeme(code); // NOLINT
        uint8_t current_precedence = *res;
        pos++;

        auto right_res = parse_expression(current_precedence);
        if (!right_res) {
            return std::unexpected(right_res.error());
        }

        auto binary_node = std::make_shared<BinaryOpNode>(BinaryOpNode{
            .left = std::move(left),
            .op = op,
            .right = std::move(*right_res) });

        left = Expression{ std::move(binary_node) };

        res = get_current_op_precedence();
        if (!res) {
            return std::unexpected(res.error());
        }
    }

    return left;
}

std::expected<Expression, uint16_t> Parser::parse_prefix() {
    switch (curr().type) {
    case TokenType::IntLiteral: {
        std::string lexeme;
        lexeme = curr().lexeme(code);

        pos++;
        return Expression{ static_cast<int32_t>(std::stoi(lexeme)) };
    }

    case TokenType::FloatLiteral: {
        std::string lexeme;
        lexeme = curr().lexeme(code);

        pos++;
        return Expression{ std::stof(lexeme) };
    }

    case TokenType::StringLiteral: {
        std::string lexeme;
        lexeme = curr().lexeme(code);

        pos++;
        return Expression{ lexeme };
    }

    case TokenType::BoolLiteral: {
        std::string lexeme;
        lexeme = curr().lexeme(code);

        pos++;
        return Expression{ lexeme == "true" };
    }

    case TokenType::OpenParen: {
        pos++;
        auto res = parse_expression(0);
        if (!res) {
            return std::unexpected(res.error());
        }

        if (curr().is_not(TokenType::CloseParen)) {
            return std::unexpected(diag.log(err::SyntaxExpectedToken, curr().location.as_string(), ")"));
        }
        pos++;
        return *res;
    }

    case TokenType::Operator: {
        std::string op = curr().lexeme(code); // NOLINT

        if (ast.prefix_operators.contains(op)) {
            pos++;

            auto res = parse_expression(10);
            if (!res) {
                return *res;
            }

            auto unary_node = std::make_shared<BinaryOpNode>(BinaryOpNode{
                .left = Expression{},
                .op = op,
                .right = std::move(*res) });

            return Expression{ std::move(unary_node) };
        }
        return std::unexpected(diag.log(err::SyntaxExpectedExpression, curr().location.as_string()));
    }

    case TokenType::Identifier: {
        std::string identifier = curr().lexeme(code);
        pos++;

        if (curr().is(TokenType::OpenParen)) {
            pos++;

            std::vector<Argument> arguments;

            if (curr().is_not(TokenType::CloseParen)) {
                while (true) {
                    std::string arg_label;

                    if (curr().is(TokenType::Identifier) && (pos + 1 < tokens.size() && tokens[pos + 1].is(TokenType::Colon))) {
                        arg_label = curr().lexeme(code);
                        pos += 2;
                    }

                    auto arg_val_res = parse_expression(0);
                    if (!arg_val_res) {
                        return std::unexpected(arg_val_res.error());
                    }

                    arguments.push_back(Argument{
                        .label = arg_label,
                        .value = std::move(*arg_val_res) });

                    if (curr().is(TokenType::Comma)) {
                        pos++;
                        continue;
                    }
                    break;
                }
            }

            if (curr().is_not(TokenType::CloseParen)) {
                return std::unexpected(diag.log(err::SyntaxExpectedToken, ")", curr().location.as_string()));
            }
            pos++;

            return Expression{ std::make_shared<CallNode>(CallNode{
                .callee = std::move(identifier),
                .arguments = std::move(arguments) }) };
        }

        auto variable_node = std::make_shared<VariableNode>(VariableNode{
            std::move(identifier) });

        return Expression{ std::move(variable_node) };
    }

    default:
        return std::unexpected(diag.log(err::SyntaxExpectedExpression, curr().location.as_string()));
    }
}

std::expected<uint8_t, uint16_t> Parser::get_current_op_precedence() {
    if (curr().is_not(TokenType::Operator)) {
        return 0;
    }

    std::string op = curr().lexeme(code); // NOLINT

    if (auto opr = ast.infix_precedences.find(op); opr != ast.infix_precedences.end()) {
        return opr->second;
    }

    return 0;
}

} // namespace prismc