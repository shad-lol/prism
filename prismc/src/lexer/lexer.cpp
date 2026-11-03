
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

#include <lexer/lexer.hpp>

namespace prismc {

// NOLINTNEXTLINE
std::expected<std::vector<Token>, uint16_t> Lexer::tokenize(const File& file) {
    code = file.code;
    location.path = &file.path;

    std::vector<Token> tokens;

    tokens.reserve(code.length() / 4);

    while (location.pos < code.length()) {
        SourceLocation comment_start = location;
        if (!skip()) {
            return std::unexpected(diag.log(err::SyntaxUnclosedComment, comment_start.as_string()));
        }

        if (location.pos >= code.length()) {
            break;
        }

        if (peek() == '\n') {
            SourceLocation newline_start = location;
            if (can_insert_newline(tokens)) {
                tokens.push_back(Token(TokenType::NewLine, 1, newline_start));
            }

            advance();
            continue;
        }

        SourceLocation token_start = location;
        uint32_t start_pos = 0;
        start_pos = location.pos;

        UnicodeChar uchar = peek_unicode();
        char chr = static_cast<char>(uchar.value);

        if (chr == '"') {
            auto res = tokenize_string();
            if (!res) {
                return std::unexpected(diag.log(err::SyntaxUnclosedStringLiteral, token_start.as_string()));
            }

            tokens.push_back(res.value());
            continue;
        }

        if (chr >= '0' && chr <= '9') {
            tokens.push_back(tokenize_number());
            continue;
        }

        if (is_identifier_start_char(uchar.value)) {
            tokens.push_back(tokenize_identifier_or_keyword());
            continue;
        }

        if (is_operator_char(uchar.value)) {
            tokens.push_back(tokenize_operator());
            continue;
        }

        advance();
        TokenType type = TokenType::Invalid;

        switch (chr) {
        case ':':
            type = TokenType::Colon;
            break;
        case ',':
            type = TokenType::Comma;
            break;
        case '.':
            type = TokenType::Dot;
            break;
        case '(':
            type = TokenType::OpenParen;
            break;
        case ')':
            type = TokenType::CloseParen;
            break;
        case '{':
            type = TokenType::OpenBrace;
            break;
        case '}':
            type = TokenType::CloseBrace;
            break;
        case '[':
            type = TokenType::OpenBracket;
            break;
        case ']':
            type = TokenType::CloseBracket;
            break;
        default:
            type = TokenType::Invalid;
            break;
        }

        if (type == TokenType::Invalid) {
            return std::unexpected(diag.log(err::SyntaxInvalidToken, token_start.as_string()));
        }

        auto length = static_cast<uint8_t>(location.pos - start_pos);
        tokens.push_back(Token{
            .type = type,
            .length = length,
            .location = token_start });
    }

    tokens.push_back(Token{
        .type = TokenType::EoF,
        .length = 0,
        .location = location });

    return tokens;
}

UnicodeChar Lexer::peek_unicode() const {
    if (location.pos >= code.length()) {
        return {
            .value = 0,
            .bytes = 0
        };
    }

    auto byte1 = static_cast<uint8_t>(code.at(location.pos));

    if (byte1 < 0x80) {
        return {
            .value = byte1,
            .bytes = 1
        };
    }

    if ((byte1 & 0xE0) == 0xC0 && location.pos + 1 < code.length()) {
        auto byte2 = static_cast<uint8_t>(code.at(location.pos + 1));
        auto code_point = static_cast<uint32_t>(((byte1 & 0x1F) << 6) | (byte2 & 0x3F));
        return {
            .value = code_point,
            .bytes = 2
        };
    }

    if ((byte1 & 0xF0) == 0xE0 && location.pos + 2 < code.length()) {
        auto byte2 = static_cast<uint8_t>(code.at(location.pos + 1));
        auto byte3 = static_cast<uint8_t>(code.at(location.pos + 2));
        auto code_point = static_cast<uint32_t>(((byte1 & 0x0F) << 12) | ((byte2 & 0x3F) << 6) | (byte3 & 0x3F));
        return {
            .value = code_point,
            .bytes = 3
        };
    }

    if ((byte1 & 0xF8) == 0xF0 && location.pos + 3 < code.length()) {
        auto byte2 = static_cast<uint8_t>(code.at(location.pos + 1));
        auto byte3 = static_cast<uint8_t>(code.at(location.pos + 2));
        auto byte4 = static_cast<uint8_t>(code.at(location.pos + 3));
        auto code_point = static_cast<uint32_t>(((byte1 & 0x07) << 18) | ((byte2 & 0x3F) << 12) | ((byte3 & 0x3F) << 6) | (byte4 & 0x3F));
        return {
            .value = code_point,
            .bytes = 4
        };
    }

    return {
        .value = byte1,
        .bytes = 1
    };
}

// NOLINTNEXTLINE
bool Lexer::is_operator_char(uint32_t code_point) const {
    if (code_point < 0x80) {
        switch (code_point) {
        case '+':
        case '-':
        case '*':
        case '/':
        case '%':
        case '=':
        case '!':
        case '<':
        case '>':
        case '&':
        case '|':
        case '^':
        case '~':
        case '?':
            return true;
        default:
            return false;
        }
    }

    if (code_point >= 0x2200 && code_point <= 0x22FF) {
        return true;
    }

    if (code_point >= 0x2190 && code_point <= 0x21FF) {
        return true;
    }

    if (code_point >= 0x2900 && code_point <= 0x29FF) {
        return true;
    }
    if (code_point >= 0x27C0 && code_point <= 0x27EF) {
        return true;
    }

    if (code_point >= 0x2300 && code_point <= 0x23FF) {
        return true;
    }
    if (code_point >= 0x25A0 && code_point <= 0x25FF) {
        return true;
    }

    return false;
}

bool Lexer::is_identifier_start_char(uint32_t code_point) const {
    if (code_point < 0x80) {
        return static_cast<bool>(std::isalpha(static_cast<unsigned char>(code_point))) || code_point == '_' || code_point == '@';
    }
    return !is_operator_char(code_point);
}

bool Lexer::is_identifier_continue_char(uint32_t code_point) const {
    if (code_point < 0x80) {
        return static_cast<bool>(std::isalnum(static_cast<unsigned char>(code_point))) || code_point == '_' || code_point == '@';
    }
    return !is_operator_char(code_point);
}

Token Lexer::tokenize_identifier_or_keyword() {
    SourceLocation start_loc = location;
    uint32_t start_pos = 0;
    start_pos = location.pos;

    advance();

    while (location.pos < code.length()) {
        auto chr = static_cast<unsigned char>(peek());

        if (static_cast<bool>(std::isalnum(chr)) || chr == '_' || chr >= 0x80) {
            advance();
        } else {
            break;
        }
    }

    std::string_view text = code.substr(start_pos, location.pos - start_pos);

    TokenType type = TokenType::Identifier;

    auto exists = keywords.find(text);
    if (exists != keywords.end()) {
        type = exists->second;
    }

    auto length = static_cast<uint8_t>(location.pos - start_pos);
    return Token{
        .type = type,
        .length = length,
        .location = start_loc
    };
}

// NOLINTNEXTLINE
Token Lexer::tokenize_operator() {
    SourceLocation start_loc = location;
    uint32_t start_pos = 0;
    start_pos = location.pos;

    while (location.pos < code.length()) {
        UnicodeChar uchar = peek_unicode();

        if (is_operator_char(uchar.value)) {
            if (uchar.value == '=' && (location.pos == start_pos)) {
                uint32_t next_pos = 0;
                next_pos = location.pos + uchar.bytes;
                if (next_pos < code.length()) {
                    char next_char = 0;
                    next_char = code.at(next_pos);
                    if (next_char == ' ' || next_char == '\t' || next_char == '\r' || next_char == '\n') {
                        for (uint8_t i = 0; i < uchar.bytes; i++) {
                            advance();
                        }
                        return Token{
                            .type = TokenType::Assign,
                            .length = 1,
                            .location = start_loc
                        };
                    }
                }
            }

            for (uint8_t i = 0; i < uchar.bytes; i++) {
                advance();
            }
        } else {
            break;
        }
    }

    auto length = static_cast<uint8_t>(location.pos - start_pos);
    return Token{
        .type = TokenType::Operator,
        .length = length,
        .location = start_loc
    };
}

std::expected<Token, bool> Lexer::tokenize_string() {
    SourceLocation start_loc = location;

    advance();

    while (peek() != '"' && peek() != '\0') {
        advance();
    }

    if (peek() == '"') {
        advance();

        auto length = static_cast<uint8_t>(location.pos - start_loc.pos);
        return Token{
            .type = TokenType::StringLiteral,
            .length = length,
            .location = start_loc
        };
    }

    return std::unexpected(false);
}

Token Lexer::tokenize_number() {
    SourceLocation start_loc = location;

    while (std::isdigit(static_cast<unsigned char>(peek())) != 0) {
        advance();
    }

    TokenType type = TokenType::IntLiteral;

    if (peek() == '.' && std::isdigit(static_cast<unsigned char>(next())) != 0) {
        type = TokenType::FloatLiteral;
        advance();

        while (std::isdigit(static_cast<unsigned char>(peek())) != 0) {
            advance();
        }
    }

    auto length = static_cast<uint8_t>(location.pos - start_loc.pos);
    return Token{
        .type = type,
        .length = length,
        .location = start_loc
    };
}

bool Lexer::can_insert_newline(const std::vector<Token>& tokens) const {
    if (tokens.empty()) {
        return false;
    }

    Token last_type = tokens.back();

    return last_type.is_one_of({ TokenType::Identifier,
                                 TokenType::Operator,
                                 TokenType::IntLiteral,
                                 TokenType::FloatLiteral,
                                 TokenType::StringLiteral,
                                 TokenType::BoolLiteral,
                                 TokenType::KwReturn,
                                 TokenType::CloseBrace,
                                 TokenType::CloseParen,
                                 TokenType::CloseBracket });
}

bool Lexer::skip() {
    uint32_t last_pos = 0;
    last_pos = location.pos;

    while (location.pos < code.length()) {
        skip_whitespace();
        skip_comment();

        if (!skip_multiline_comment()) {
            return false;
        }

        if (location.pos == last_pos) {
            break;
        }
        last_pos = location.pos;
    }
    return true;
}

void Lexer::skip_whitespace() {
    while (location.pos < code.length()) {
        char chr = peek();
        if (chr == ' ' || chr == '\t' || chr == '\r') {
            advance();
        } else {
            break;
        }
    }
}

void Lexer::skip_comment() {
    if (peek() == '/' && next() == '/') {
        while (peek() != '\n' && peek() != '\0') {
            advance();
        }
    }
}

bool Lexer::skip_multiline_comment() {
    if (peek() == '/' && next() == '*') {
        advance();
        advance();

        while (location.pos < code.length()) {
            if (peek() == '*' && next() == '/') {
                advance();
                advance();
                return true;
            }
            advance();
        }
        return false;
    }
    return true;
}

char Lexer::peek() const {
    if (location.pos >= code.length()) {
        return '\0';
    }
    return code.at(location.pos);
}

char Lexer::next() const {
    if (location.pos + 1 >= code.length()) {
        return '\0';
    }
    return code.at(location.pos + 1);
}

char Lexer::advance() {
    if (location.pos >= code.length()) {
        return '\0';
    }

    char chr = 0;
    chr = code.at(location.pos);

    location.column++;

    if (chr == '\n') {
        location.line++;
        location.column = 1;
    }

    location.pos++;
    return chr;
}

} // namespace prismc