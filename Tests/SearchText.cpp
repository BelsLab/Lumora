#include "SearchText.hpp"
#include <iostream>
#include <stdexcept>

using namespace Lumora::SearchText;
namespace {
void expect(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
}

int main() {
    try {
        std::string query = "A";
        expect(AppendClipboard(query, "  \r\n\tRơi\ttự do \t\r\nignore") &&
                   query == "ARơi tự do", "first nonblank line, trimming, tabs and accents");
        expect(!AppendClipboard(query, " \t\r\n") && query == "ARơi tự do", "blank clipboard");
        expect(AppendClipboard(query, " / ") && query == "ARơi tự do/", "literal pasted slash");
        expect(AppendCodepoint(query, 0x1f50e) && query == "ARơi tự do/🔎", "typed Unicode scalar");
        for (unsigned cp : {0u, 31u, 0x7fu, 0x85u, 0xd800u, 0xdfffu, 0x110000u, static_cast<unsigned>(-1)})
            expect(!AppendCodepoint(query, cp), "reject nonprintable or nonscalar typed codepoint");

        query.assign(70, 'x');
        expect(!AppendClipboard(query, "ếa") && query.size() == 70, "stop before splitting a three-byte scalar");
        expect(AppendClipboard(query, "éa") && query.size() == 72 && query.ends_with("é"),
               "exact fit of two-byte scalar");
        expect(!AppendClipboard(query, "b") && !AppendCodepoint(query, 'b'), "stay within 72 bytes");
        query.assign(68, 'x');
        expect(AppendClipboard(query, "🔎z") && query.size() == 72 && query.ends_with("🔎"), "exact four-byte fit");
        query.clear();
        expect(AppendClipboard(query, "ok\xc0\xaf\xed\xa0\x80\xf4\x90\x80\x80\x7f\xc2\x85\x01" " Việt\xf0\x9f") &&
                   query == "ok Việt", "skip malformed UTF-8 and controls, preserve valid scalars");
        query.clear();
        expect(!AppendClipboard(query, "\xf0\x9f") && query.empty(), "truncated input does not add bytes");
        std::cout << "Search text checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
