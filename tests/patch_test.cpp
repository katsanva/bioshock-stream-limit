// The patch against an image in memory: the right build, the five operands and the buffer pointer, nothing else.
#include "patch.h"

#include <cstdio>
#include <cstring>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

struct Fake {
    std::vector<uint8_t> bytes = std::vector<uint8_t>(bsl::kSizeOfImage);
    bsl::Image image{bytes.data(), bsl::kTimeDateStamp, bsl::kSizeOfImage};

    Fake() {
        for (uint32_t rva : bsl::kLimitRvas) set(rva, bsl::kOldLimit);
    }
    void set(uint32_t rva, uint32_t value) { std::memcpy(bytes.data() + rva, &value, sizeof value); }
    uint32_t get(uint32_t rva) const {
        uint32_t value = 0;
        std::memcpy(&value, bytes.data() + rva, sizeof value);
        return value;
    }
    bool all(uint32_t value) const {
        for (uint32_t rva : bsl::kLimitRvas)
            if (get(rva) != value) return false;
        return true;
    }
};

int writes = 0;
bool plainWrite(uint8_t* at, uint32_t value) {
    ++writes;
    std::memcpy(at, &value, sizeof value);
    return true;
}
bool failingWrite(uint8_t*, uint32_t) { return false; }

Fake* allocating = nullptr; // the engine allocates its buffer right after the first operand is written
bool allocatingWrite(uint8_t* at, uint32_t value) {
    plainWrite(at, value);
    allocating->set(bsl::kBufferRva, 0x10000000);
    return true;
}

} // namespace

int main() {
    {
        Fake fake;
        writes = 0;
        check(bsl::apply(fake.image, plainWrite) == bsl::Result::Raised, "original values are raised");
        check(fake.all(bsl::kNewLimit), "all five hold the new limit");
        check(writes == 5, "five writes");
    }
    {
        Fake fake;
        for (uint32_t rva : bsl::kLimitRvas) fake.set(rva, bsl::kNewLimit);
        writes = 0;
        check(bsl::apply(fake.image, plainWrite) == bsl::Result::AlreadyRaised, "a second copy sees it raised");
        check(writes == 0, "a second copy writes nothing");
    }
    {
        Fake fake;
        fake.set(bsl::kLimitRvas[2], bsl::kNewLimit);
        writes = 0;
        check(bsl::apply(fake.image, plainWrite) == bsl::Result::Unexpected, "mixed values are refused");
        check(writes == 0, "mixed values: nothing written");
    }
    {
        Fake fake;
        fake.set(bsl::kLimitRvas[4], 0x12345678);
        check(bsl::apply(fake.image, plainWrite) == bsl::Result::Unexpected, "a foreign value is refused");
        check(fake.get(bsl::kLimitRvas[0]) == bsl::kOldLimit, "a foreign value: nothing written");
    }
    {
        Fake fake;
        fake.image.timeDateStamp += 1;
        check(bsl::apply(fake.image, plainWrite) == bsl::Result::UnknownBuild, "another build is refused");
        check(fake.all(bsl::kOldLimit), "another build: nothing written");
    }
    {
        Fake fake;
        fake.set(bsl::kBufferRva, 0x10000000);
        check(bsl::apply(fake.image, plainWrite) == bsl::Result::BufferExists, "an allocated buffer is refused");
        check(fake.all(bsl::kOldLimit), "an allocated buffer: nothing written");
    }
    {
        Fake fake;
        allocating = &fake;
        check(bsl::apply(fake.image, allocatingWrite) == bsl::Result::BufferExists, "allocation mid-patch stops it");
        check(fake.get(bsl::kLimitRvas[0]) == bsl::kNewLimit && fake.get(bsl::kLimitRvas[1]) == bsl::kOldLimit,
              "allocation mid-patch: only the first allocation operand raised, no check above the buffer");
    }
    {
        Fake fake;
        check(bsl::apply(fake.image, failingWrite) == bsl::Result::WriteFailed, "an unwritable page is reported");
    }

    if (failures == 0) std::printf("all patch checks passed\n");
    return failures == 0 ? 0 : 1;
}
