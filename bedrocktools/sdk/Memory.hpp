#pragma once
#include <cstddef>
#include <cstdint>
namespace bedrocktools::sdk {
template<class T> T field(const void* ptr, size_t offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(ptr)+offset);
}
}
