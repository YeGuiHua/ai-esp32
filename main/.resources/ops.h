#pragma once
#include <cstdint>
#include <string_view>

namespace OpsSoundLable {
    extern const char ops_hello_start[] asm("_binary_hello_ops_start");
    extern const char ops_hello_end[] asm("_binary_hello_ops_end");
    static const std::string_view ops_hello {
        static_cast<const char*>(ops_hello_start),
        static_cast<size_t>(ops_hello_end - ops_hello_start)
    };

    extern const char ops_0_start[] asm("_binary_0_ops_start");
    extern const char ops_0_end[] asm("_binary_0_ops_end");
    static const std::string_view ops_0 {
        static_cast<const char*>(ops_0_start),
        static_cast<size_t>(ops_0_end - ops_0_start)
    };

    extern const char ops_1_start[] asm("_binary_1_ops_start");
    extern const char ops_1_end[] asm("_binary_1_ops_end");
    static const std::string_view ops_1 {
        static_cast<const char*>(ops_1_start),
        static_cast<size_t>(ops_1_end - ops_1_start)
    };

    extern const char ops_2_start[] asm("_binary_2_ops_start");
    extern const char ops_2_end[] asm("_binary_2_ops_end");
    static const std::string_view ops_2 {
        static_cast<const char*>(ops_2_start),
        static_cast<size_t>(ops_2_end - ops_2_start)
    };

    extern const char ops_3_start[] asm("_binary_3_ops_start");
    extern const char ops_3_end[] asm("_binary_3_ops_end");
    static const std::string_view ops_3 {
        static_cast<const char*>(ops_3_start),
        static_cast<size_t>(ops_3_end - ops_3_start)
    };

    extern const char ops_4_start[] asm("_binary_4_ops_start");
    extern const char ops_4_end[] asm("_binary_4_ops_end");
    static const std::string_view ops_4 {
        static_cast<const char*>(ops_4_start),
        static_cast<size_t>(ops_4_end - ops_4_start)
    };

    extern const char ops_5_start[] asm("_binary_5_ops_start");
    extern const char ops_5_end[] asm("_binary_5_ops_end");
    static const std::string_view ops_5 {
        static_cast<const char*>(ops_5_start),
        static_cast<size_t>(ops_5_end - ops_5_start)
    };

    extern const char ops_6_start[] asm("_binary_6_ops_start");
    extern const char ops_6_end[] asm("_binary_6_ops_end");
    static const std::string_view ops_6 {
        static_cast<const char*>(ops_6_start),
        static_cast<size_t>(ops_6_end - ops_6_start)
    };

    extern const char ops_7_start[] asm("_binary_7_ops_start");
    extern const char ops_7_end[] asm("_binary_7_ops_end");
    static const std::string_view ops_7 {
        static_cast<const char*>(ops_7_start),
        static_cast<size_t>(ops_7_end - ops_7_start)
    };

    extern const char ops_8_start[] asm("_binary_8_ops_start");
    extern const char ops_8_end[] asm("_binary_8_ops_end");
    static const std::string_view ops_8 {
        static_cast<const char*>(ops_8_start),
        static_cast<size_t>(ops_8_end - ops_8_start)
    };

    extern const char ops_9_start[] asm("_binary_9_ops_start");
    extern const char ops_9_end[] asm("_binary_9_ops_end");
    static const std::string_view ops_9 {
        static_cast<const char*>(ops_9_start),
        static_cast<size_t>(ops_9_end - ops_9_start)
    };

    static const std::string_view DIGIT_AUDIO[] = {
        ops_0, ops_1, ops_2, ops_3, ops_4,
        ops_5, ops_6, ops_7, ops_8, ops_9
    };
}

struct OpsHeaderStructure {
    uint8_t type;
    uint8_t reserved;
    uint16_t payload_size;
    uint8_t payload[];
} __attribute__((packed));