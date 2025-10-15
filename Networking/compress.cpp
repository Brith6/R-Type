/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** compress
*/

#include <iostream>
#include <zlib.h>
#include <vector>
#include <lz4frame.h>

std::vector<u_int8_t> compress_lz4(const std::vector<u_int8_t> &input)
{
    LZ4F_preferences_t prefs = LZ4F_preferences_t();
    std::size_t max_size = LZ4F_compressFrameBound(input.size(), &prefs);

    std::vector<u_int8_t> output(max_size);
    std::size_t compressed_size = LZ4F_compressFrame(output.data(), max_size, input.data(), input.size(), &prefs);

    if (LZ4F_isError(compressed_size))
        throw std::runtime_error(LZ4F_getErrorName(compressed_size));
    output.resize(compressed_size);
    return output;
}

std::vector<u_int8_t> decompress_lz4(const std::vector<u_int8_t> &input)
{
    LZ4F_decompressionContext_t ctx = LZ4F_decompressionContext_t();
    LZ4F_createDecompressionContext(&ctx, LZ4F_VERSION);

    std::size_t src_size = input.size();
    std::size_t dst_size = 1024 * 64;
    std::vector<u_int8_t> output(dst_size);

    std::size_t decompress_size = dst_size;
    std::size_t src_pos = 0;

    auto code = LZ4F_decompress(ctx, output.data(), &decompress_size, input.data(), &src_size, nullptr);
    if (LZ4F_isError(code))
        throw std::runtime_error(LZ4F_getErrorName(code));
    output.resize(decompress_size);
    LZ4F_freeDecompressionContext(ctx);
    return output;
}
