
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

#include <lexer/token.hpp>

namespace prismc {

constexpr std::string_view as_string(TokenType type) {
    switch (type) {
    case TokenType::EoF:
        return "EoF";
    case TokenType::Invalid:
        return "Invalid";

    case TokenType::Identifier:
        return "Identifier";
    case TokenType::IntLiteral:
        return "IntLiteral";
    case TokenType::FloatLiteral:
        return "FloatLiteral";
    case TokenType::StringLiteral:
        return "StringLiteral";
    case TokenType::BoolLiteral:
        return "BoolLiteral";

    case TokenType::Operator:
        return "Operator";

    case TokenType::Assign:
        return "Assign";
    case TokenType::Colon:
        return "Colon";
    case TokenType::NewLine:
        return "NewLine";
    case TokenType::Comma:
        return "Comma";
    case TokenType::Dot:
        return "Dot";

    case TokenType::OpenParen:
        return "OpenParen";
    case TokenType::CloseParen:
        return "CloseParen";
    case TokenType::OpenBrace:
        return "OpenBrace";
    case TokenType::CloseBrace:
        return "CloseBrace";
    case TokenType::OpenBracket:
        return "OpenBracket";
    case TokenType::CloseBracket:
        return "CloseBracket";

    case TokenType::KwLet:
        return "KwLet";
    case TokenType::KwVar:
        return "KwVar";
    case TokenType::KwFunc:
        return "KwFunc";
    case TokenType::KwStruct:
        return "KwStruct";
    case TokenType::KwEntry:
        return "KwEntry";
    case TokenType::KwReturn:
        return "KwReturn";
    case TokenType::KwIf:
        return "KwIf";
    case TokenType::KwElse:
        return "KwElse";
    case TokenType::KwWhile:
        return "KwWhile";
    case TokenType::KwImport:
        return "KwImport";
    case TokenType::KwPublic:
        return "KwPublic";
    case TokenType::KwPrivate:
        return "KwPrivate";
    }

    return "Unknown";
}

bool Token::is(TokenType type) const {
    return this->type == type;
}

bool Token::is_not(TokenType type) const {
    return this->type != type;
}

bool Token::is_one_of(std::initializer_list<TokenType> types) const {
    return std::ranges::contains(types, this->type);
}

std::string Token::as_string(std::string_view code) const {
    std::string_view lexeme = std::string_view(code).substr(location.pos, length);

    if (type == TokenType::NewLine) {
#ifdef _WIN32
        if (GetConsoleOutputCP() == 65001) {
            lexeme = "⏎";
        } else {
            lexeme = "\\n";
        }
#else
        lexemme = "⏎";
#endif
    }

    return std::format("{}: {} '{}'",
                       location.as_string(),
                       prismc::as_string(type),
                       lexeme);
}

std::string Token::lexeme(std::string_view code) const {
    return std::string(code).substr(location.pos, length);
}

} // namespace prismc