#pragma once

#include <sodium/utils.h>

#include <optional>
#include <string>

#include "maybe_string.hpp"

namespace base64 {
const int default_variant = sodium_base64_VARIANT_URLSAFE_NO_PADDING;
const int data_url_variant = sodium_base64_VARIANT_ORIGINAL_NO_PADDING;

std::string encode(const std::string& data,
                   const int variant = default_variant);
void encode_into(const std::string& data, std::string& encoded,
                 std::size_t offset, const int variant = default_variant);

std::size_t encoded_size(std::size_t input_length,
                         const int variant = default_variant);

maybe_string decode(const std::string& encoded,
                    const int variant = default_variant);
} // namespace base64
