#pragma once

#include <charconv>
#include <format>
#include <iostream>
#include <print>
#include <string>
#include <string_view>
#include <unordered_map>
#include <array>
#include <algorithm>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#endif

struct default_handler {
    [[noreturn]] void operator()(uint16_t error_code) const { std::exit(error_code); }
};

template <typename T>
concept Error = requires {
    typename T::value_type;
    typename T::error_type;
} && std::same_as<typename T::error_type, uint16_t>;

template <typename F = default_handler>
    requires std::invocable<F, uint16_t>
inline void verify(uint16_t err, F&& handler = F{}) {
    if (err != 0) {
        std::forward<F>(handler)(err);
    }
}

template <Error E, typename F = default_handler>
    requires std::invocable<F, uint16_t>
inline void verify(const E& err, F&& handler = F{}) {
    if (!err) {
        std::forward<F>(handler)(err.error());
    }
}

class Diagnostics {
public:
    bool silent = false; // NOLINT

    Diagnostics() {
        registry[unknown_code] = "[100, 181, 246][Diagnostics][/] Unknown code: [100, 181, 246]0x${code}[/].";
        registry[wrong_arguement_count] = "[100, 181, 246][Diagnostics][/] Format error for code [100, 181, 246]0x${code}[/]: Wrong argument count.";
        registry[alreagy_registered] = "[100, 181, 246][Diagnostics][/] Code [100, 181, 246]0x${code}[/] is already registered.";

#ifdef _WIN32
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
        DWORD dwMode = 0;

        if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &dwMode) != FALSE) {
            SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
        if (hErr != INVALID_HANDLE_VALUE && GetConsoleMode(hErr, &dwMode) != FALSE) {
            SetConsoleMode(hErr, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
#endif
    }

    void register_code(uint16_t hex_code, std::string_view text_template) {
        if (registry.contains(hex_code)) {
            std::array<char, 9> buffer{};

            auto [ptr, ec] = std::to_chars(buffer.data(), std::next(buffer.data(), buffer.size()), hex_code, 16);

            std::transform(buffer.data(), ptr, buffer.data(), [](char chr) -> char {
                return (chr >= 'a' && chr <= 'f') ? static_cast<char>(chr - 32) : chr;
            });

            (void)log(alreagy_registered, std::string_view(buffer.data(), ptr));
        }

        registry[hex_code] = std::string(text_template);
    }

    template <typename... Args>
    [[nodiscard]] uint16_t log(uint16_t hex_code, Args&&... args) const {
        auto msg = registry.find(hex_code);

        if (msg == registry.end()) {
            std::array<char, 9> buffer{};

            auto [ptr, ec] = std::to_chars(buffer.data(), std::next(buffer.data(), buffer.size()), hex_code, 16);

            std::transform(buffer.data(), ptr, buffer.data(), [](char chr) -> char {
                return (chr >= 'a' && chr <= 'f') ? static_cast<char>(chr - 32) : chr;
            });

            return log(unknown_code, std::string_view(buffer.data(), ptr));
        }

        std::string text = replace_variables(msg->second);
        std::string message;
        try {
            message = std::vformat(text, std::make_format_args(args...));
        } catch (...) {
            std::array<char, 9> buffer{};

            auto [ptr, ec] = std::to_chars(buffer.data(), std::next(buffer.data(), buffer.size()), hex_code, 16);

            std::transform(buffer.data(), ptr, buffer.data(), [](char chr) -> char {
                return (chr >= 'a' && chr <= 'f') ? static_cast<char>(chr - 32) : chr;
            });

            return log(wrong_arguement_count, std::string_view(buffer.data(), ptr));
        }

        message = parse_colors(message) + "\033[0m";
        uint8_t severity = hex_code >> 12;

        if (severity == 1) {
            if (!silent)
                std::println(std::cout, "{}", message);
            return 0x1000;
        }

        std::string prefix = generate_prefix(severity, hex_code);
        std::ostream& os = (severity == 0xE || severity == 0xF) ? std::cerr : std::cout;

        if (!silent)
            std::println(os, "{}{}", prefix, message);

        if (severity == 0xF)
            std::exit(hex_code);

        return hex_code;
    }

private:
    static constexpr uint16_t unknown_code = 0xF001;
    static constexpr uint16_t wrong_arguement_count = 0xF002;
    static constexpr uint16_t alreagy_registered = 0xA003;

    std::unordered_map<uint16_t, std::string> registry;

    static std::string replace_variables(std::string text) {
        size_t pos = 0;
        while ((pos = text.find("${", pos)) != std::string::npos) {
            if (size_t end = text.find('}', pos); end != std::string::npos) {
                text.replace(pos, end - pos + 1, "{}");
                pos += 2;
            } else
                break;
        }
        return text;
    }

    static std::string parse_colors(std::string_view text) {
        std::string result;
        result.reserve(text.size() * 2);

        size_t i = 0;
        while (i < text.size()) {
            if (text.substr(i).starts_with("[/]")) {
                result += "\033[0m";
                i += 3;
                continue;
            }

            if (text[i] == '[') {
                size_t close_bracket = text.find(']', i);
                if (close_bracket != std::string_view::npos) {
                    std::string_view inside = text.substr(i + 1, close_bracket - i - 1);

                    int r = 0, g = 0, b = 0;
                    size_t sub_idx = 0;

                    auto read_num = [&](size_t& idx) -> int {
                        while (idx < inside.size() && inside[idx] == ' ')
                            idx++;
                        int val = 0;
                        bool has_digits = false;
                        while (idx < inside.size() && inside[idx] >= '0' && inside[idx] <= '9') {
                            val = val * 10 + (inside[idx] - '0');
                            idx++;
                            has_digits = true;
                        }
                        while (idx < inside.size() && inside[idx] == ' ')
                            idx++;
                        return has_digits ? val : -1;
                    };

                    r = read_num(sub_idx);
                    bool ok1 = (sub_idx < inside.size() && inside[sub_idx++] == ',');
                    g = read_num(sub_idx);
                    bool ok2 = (sub_idx < inside.size() && inside[sub_idx++] == ',');
                    b = read_num(sub_idx);

                    if (r >= 0 && g >= 0 && b >= 0 && ok1 && ok2 && sub_idx == inside.size()) {
                        std::format_to(std::back_inserter(result), "\033[38;2;{};{};{}m", r, g, b);
                        i = close_bracket + 1;
                        continue;
                    }
                }
            }

            result += text[i++];
        }
        return result;
    }

    static std::string generate_prefix(uint8_t severity, uint16_t hex_code) {
        std::string_view name;
        std::string_view color;

        // NOLINTBEGIN
        switch (severity) {
        case 0x0:
            name = "success";
            color = "[34, 206, 91]";
            break;
        case 0x1:
            name = "text";
            color = "[240, 240, 240]";
            break;
        case 0x9:
            name = "info";
            color = "[0, 190, 255]";
            break;
        case 0xA:
            name = "warning";
            color = "[249, 107, 6]";
            break;
        case 0xE:
            name = "error";
            color = "[238, 43, 43]";
            break;
        case 0xC:
            name = "syntax error";
            color = "[233, 63, 37]";
            break;
        case 0xF:
            name = "fatal error";
            color = "[189, 15, 15]";
            break;
        default:
            name = "unknown";
            color = "[128, 128, 128]";
            break;
        }
        // NOLINTEND

        std::array<char, 9> buffer{};
        auto [ptr, ec] = std::to_chars(buffer.data(), std::next(buffer.data(), buffer.size()), hex_code, 16);

        std::transform(buffer.data(), ptr, buffer.data(), [](char chr) -> char {
            return (chr >= 'a' && chr <= 'f') ? static_cast<char>(chr - 32) : chr;
        });

        std::string_view hex = std::string_view(buffer.data(), ptr);

        std::string prefix = std::format("{}{}[/]([100, 181, 246]0x{:0>4}[/]): ", color, name, hex);

        return parse_colors(prefix);
    }
};