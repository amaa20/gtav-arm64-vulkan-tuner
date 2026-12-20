// gtav-arm64-vulkan-tuner : RPF7 archive validator
// Build: g++ -std=c++17 -O2 -o rpfcheck main.cpp
//
// Usage:
//   ./rpfcheck [game_dir]        validate x64a.rpf .. x64w.rpf in game_dir (default: .)
//   ./rpfcheck --file <x.rpf>    validate a single archive header

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// "RPF7" read as a big-endian integer (bytes 52 50 46 37 on disk).
constexpr uint32_t RPF7_MAGIC = 0x52504637;

// Encryption flags, read as little-endian uint32 from header offset 12.
constexpr uint32_t ENC_NONE = 0x4E45504F; // "OPEN"
constexpr uint32_t ENC_AES  = 0x0FFFFFF9;
constexpr uint32_t ENC_NG   = 0x0FEFFFFF;

struct RpfHeader {
    uint32_t magic;
    uint32_t entryCount;
    uint32_t namesLength;
    uint32_t encryption;
};

enum class Status { Ok, Missing, Empty, TooSmall, BadMagic, BadHeader, ReadError };

static uint32_t be32(const unsigned char* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}
static uint32_t le32(const unsigned char* p) {
    return (uint32_t(p[3]) << 24) | (uint32_t(p[2]) << 16) | (uint32_t(p[1]) << 8) | p[0];
}

static const char* encName(uint32_t e) {
    switch (e) {
        case ENC_NONE: return "none (OPEN)";
        case ENC_AES:  return "AES";
        case ENC_NG:   return "NG";
        default:       return "unknown";
    }
}

static const char* statusText(Status s) {
    switch (s) {
        case Status::Ok:        return "OK";
        case Status::Missing:   return "MISSING";
        case Status::Empty:     return "EMPTY (0 bytes)";
        case Status::TooSmall:  return "TRUNCATED (smaller than header)";
        case Status::BadMagic:  return "BAD MAGIC (not RPF7)";
        case Status::BadHeader: return "BAD HEADER (implausible values)";
        case Status::ReadError: return "READ ERROR";
    }
    return "?";
}

static Status validateRpf(const fs::path& path, RpfHeader& hdr, uintmax_t& size) {
    std::error_code ec;
    if (!fs::exists(path, ec) || !fs::is_regular_file(path, ec)) return Status::Missing;

    size = fs::file_size(path, ec);
    if (ec) return Status::ReadError;
    if (size == 0) return Status::Empty;
    if (size < 16) return Status::TooSmall;

    std::ifstream f(path, std::ios::binary);
    if (!f) return Status::ReadError;

    unsigned char buf[16];
    if (!f.read(reinterpret_cast<char*>(buf), sizeof(buf))) return Status::ReadError;

    hdr.magic       = be32(buf);
    hdr.entryCount  = le32(buf + 4);
    hdr.namesLength = le32(buf + 8);
    hdr.encryption  = le32(buf + 12);

    if (hdr.magic != RPF7_MAGIC) return Status::BadMagic;

    // Table of contents: 16 bytes per entry, followed by the names block.
    const uint64_t tocBytes = uint64_t(hdr.entryCount) * 16u + hdr.namesLength;
    if (hdr.entryCount == 0 || tocBytes + 16u > size) return Status::BadHeader;

    return Status::Ok;
}

static std::vector<std::string> expectedArchives() {
    std::vector<std::string> v;
    for (char c = 'a'; c <= 'w'; ++c) v.push_back(std::string("x64") + c + ".rpf");
    return v;
}

int main(int argc, char** argv) {
    if (argc >= 3 && std::strcmp(argv[1], "--file") == 0) {
        RpfHeader h{};
        uintmax_t sz = 0;
        Status s = validateRpf(argv[2], h, sz);
        std::printf("%s : %s\n", argv[2], statusText(s));
        if (s == Status::Ok)
            std::printf("  entries=%u  names=%u bytes  encryption=%s  size=%ju bytes\n",
                        h.entryCount, h.namesLength, encName(h.encryption), sz);
        return s == Status::Ok ? 0 : 1;
    }

    const fs::path dir = (argc >= 2) ? fs::path(argv[1]) : fs::path(".");
    if (!fs::is_directory(dir)) {
        std::fprintf(stderr, "Error: '%s' is not a directory.\n", dir.string().c_str());
        return 2;
    }

    const auto files = expectedArchives();
    int ok = 0, bad = 0;
    uintmax_t total = 0;

    std::printf("Scanning: %s\n\n", fs::absolute(dir).string().c_str());
    for (const auto& name : files) {
        RpfHeader h{};
        uintmax_t sz = 0;
        Status s = validateRpf(dir / name, h, sz);
        if (s == Status::Ok) {
            ++ok;
            total += sz;
            std::printf("[ OK ] %-10s %9.1f MiB  entries=%-6u enc=%s\n", name.c_str(),
                        sz / 1048576.0, h.entryCount, encName(h.encryption));
        } else {
            ++bad;
            std::printf("[FAIL] %-10s %s\n", name.c_str(), statusText(s));
        }
    }

    std::printf("\nSummary: %d/%zu archives valid, %d problem(s). Valid total: %.2f GiB\n", ok,
                files.size(), bad, total / 1073741824.0);
    if (bad) std::printf("Re-copy or re-verify the failed files before launching the game.\n");
    return bad ? 1 : 0;
}
