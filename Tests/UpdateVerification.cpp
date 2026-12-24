#include "UpdateVerification.hpp"
#include <iostream>
#include <string>

int main() {
    using namespace Lumora::Update;
    const std::string name = "Lumora-v0.2.2-windows-x64-setup.exe";
    const std::string digest = "0123456789abcdef0123456789ABCDEF0123456789abcdef0123456789ABCDEF";
    const std::string row = digest + "  " + name;
    int failures = 0;
    auto check = [&](bool ok, const char* why) {
        if (!ok) { std::cerr << why << '\n'; ++failures; }
    };
    auto reject = [&](const std::string& data, const char* why) {
        try { (void)ExpectedDigest(data, name); check(false, why); }
        catch (const std::runtime_error&) {}
    };
    try {
        auto d = ExpectedDigest(std::string(64, '0') + "  unrelated.zip\n" + row + "\r\n", name);
        check(d[0] == 0x01 && d[7] == 0xef && d[8] == 0x01 && d[31] == 0xef, "decode digest");
        check(ExpectedDigest(digest + " *" + name, name) == d, "binary mode/no newline");
        auto other = d;
        other[31] ^= 1;
        check(Matches(d, d, 2, 2), "equal digest and size");
        check(!Matches(other, d, 2, 2), "different digest");
        check(!Matches(d, d, 2, 3), "size mismatch");
        check(!Matches(d, d, MaxInstaller + 1, MaxInstaller + 1), "oversize");
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; ++failures; }
    reject("", "empty"); reject(row + "\n" + row + "\n", "duplicate");
    reject(digest + "  " + name + ".old\n", "suffix name");
    reject(digest + "  ../" + name + "\n", "path");
    reject(digest + " " + name, "separator");
    reject(std::string(64, 'z') + "  " + name, "nonhex");
    reject(row + "\nnot a checksum\n", "bad second row");
    reject(std::string(MaxManifest + 1, ' '), "oversized manifest");
    if (failures == 0) std::cout << "Update manifest checks passed\n";
    return failures ? 1 : 0;
}
