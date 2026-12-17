#pragma once
#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string_view>

inline int integer(std::string_view text) {
    int value;
    auto end = text.data() + text.size();
    auto parsed = std::from_chars(text.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end)
        throw std::invalid_argument("Ожидалось целое число в диапазоне int");
    return value;
}

template<class Action>
int run(bool valid, const char* usage, Action action) {
    if (!valid) {
        std::cerr << usage << '\n';
        return 1;
    }
    try {
        action();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
