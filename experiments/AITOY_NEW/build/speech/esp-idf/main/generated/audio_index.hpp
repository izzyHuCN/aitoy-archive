#pragma once
#include <cstddef>
#include <string_view>
struct HybridAudioIndexRow { std::string_view id; std::size_t offset,size; std::string_view codec; };
inline constexpr HybridAudioIndexRow hybrid_audio_index[] = {
    {"belly_1",0u,8020u,"ogg_opus"},
    {"belly_3",8020u,8493u,"ogg_opus"},
    {"boot",16513u,9634u,"ogg_opus"},
    {"foot_1",26147u,9137u,"ogg_opus"},
    {"hand_1",35284u,7460u,"ogg_opus"},
    {"hat_1",42744u,8077u,"ogg_opus"},
    {"head_1",50821u,9001u,"ogg_opus"},
    {"head_2",59822u,8440u,"ogg_opus"},
    {"nose_1",68262u,9192u,"ogg_opus"},
    {"wake",77454u,10148u,"ogg_opus"},
};
