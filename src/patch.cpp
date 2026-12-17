#include "patch.h"

#include <cstring>

namespace bsl {
namespace {

uint32_t read(const uint8_t* at) {
    uint32_t value = 0;
    std::memcpy(&value, at, sizeof value);
    return value;
}

bool bufferExists(const Image& image) { return read(image.base + kBufferRva) != 0; } // a 32-bit pointer

} // namespace

Result apply(const Image& image, WriteFn write) {
    if (image.timeDateStamp != kTimeDateStamp || image.sizeOfImage != kSizeOfImage) return Result::UnknownBuild;

    int raised = 0;
    for (uint32_t rva : kLimitRvas) {
        const uint32_t now = read(image.base + rva);
        if (now == kNewLimit) ++raised;
        else if (now != kOldLimit) return Result::Unexpected;
    }
    if (raised == static_cast<int>(sizeof kLimitRvas / sizeof kLimitRvas[0])) return Result::AlreadyRaised;
    if (raised != 0) return Result::Unexpected;

    for (uint32_t rva : kLimitRvas) {
        if (bufferExists(image)) return Result::BufferExists;
        if (!write(image.base + rva, kNewLimit)) return Result::WriteFailed;
    }
    return Result::Raised;
}

const char* describe(Result result) {
    switch (result) {
    case Result::Raised: return "streamed textures raised to 22 MB (was 5.6 MB)";
    case Result::AlreadyRaised: return "already raised by another copy of this patch - left alone";
    case Result::UnknownBuild: return "not the Steam Legacy Edition build of 2026-12-11 - left alone";
    case Result::Unexpected: return "an operand holds an unexpected value - left alone";
    case Result::BufferExists: return "the engine already has its buffer - left alone";
    case Result::WriteFailed: return "an operand could not be written";
    }
    return "?";
}

} // namespace bsl
