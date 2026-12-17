#pragma once

#include <cstdint>

namespace bsl {

// BioshockHD.exe reads every streamed texture through one buffer and skips a texture larger than it. The buffer and
// the four checks of its size hold 0x59C198 bytes: a 2048 texture fits, a 4096 one does not.
constexpr uint32_t kOldLimit = 0x59C198;
constexpr uint32_t kNewLimit = 0x1600000; // a 4096 DXT5 texture with its mips is 22,369,622 bytes

// The one build the RVAs below were derived for: the Steam "Legacy Edition" of 2026-12-11.
constexpr uint32_t kTimeDateStamp = 0x6B1C5B22;
constexpr uint32_t kSizeOfImage = 0x01B94000;

// The buffer's pointer, allocated once while it is null.
constexpr uint32_t kBufferRva = 0x1888F0C;
// The operands that hold the size: the two allocations first, then the streaming thread, the reader and the merging
// of neighbouring reads. The allocations must come first: a check is raised only while no buffer exists, so it can
// never allow more than the buffer holds.
constexpr uint32_t kLimitRvas[] = {0x4E0085, 0x7132C9, 0x597503, 0x73BC84, 0x73BED4};

struct Image {
    uint8_t* base;
    uint32_t timeDateStamp;
    uint32_t sizeOfImage;
};

enum class Result {
    Raised,        // all five written
    AlreadyRaised, // all five already held kNewLimit: another copy of this patch ran first
    UnknownBuild,  // not the build the RVAs belong to
    Unexpected,    // the right build, but an operand holds neither size
    BufferExists,  // the engine allocated its buffer before the patch ran
    WriteFailed,   // a page could not be made writable; earlier operands may already be raised
};

// Writes one operand; returns false when the page cannot be written.
using WriteFn = bool (*)(uint8_t* at, uint32_t value);

Result apply(const Image& image, WriteFn write);
const char* describe(Result result);

} // namespace bsl
