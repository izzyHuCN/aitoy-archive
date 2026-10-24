#pragma once
#include <string_view>
#include <cstddef>
struct PcmRow { std::string_view id; std::size_t offset, size; };
inline constexpr PcmRow pcm_index[] = {
    {"belly_1", 0u, 102016u},
    {"belly_3", 102016u, 107392u},
    {"boot", 209408u, 118144u},
    {"foot_1", 327552u, 113536u},
    {"hand_1", 441088u, 95872u},
    {"hat_1", 536960u, 102016u},
    {"head_1", 638976u, 113536u},
    {"head_2", 752512u, 107392u},
    {"nose_1", 859904u, 113536u},
    {"wake", 973440u, 130432u},
};
