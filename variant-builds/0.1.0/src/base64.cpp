#include "base64.hpp"

#include <crow/logging.h>
#include <sodium.h>

#include "assert.hpp"

std::string base64::encode(const std::string& data, const int variant) {
  std::string encoded;

  // size includes a trailing null
  // c.f. https://doc.libsodium.org/helpers#base64-encoding-decoding
  encoded.resize(encoded_size(data.size()) + 1);

  char* got = sodium_bin2base64(encoded.data(), encoded.size(),
                                (const unsigned char*)data.data(), data.size(),
                                variant);

  assert(got == encoded.data());

  // validate and then remove trailing null
  assert(0 == encoded.back());
  do {
    encoded.resize(encoded.size() - 1);
  } while (0 == encoded.back());

  return encoded;
}

void base64::encode_into(const std::string& data, std::string& encoded,
                         std::size_t offset, const int variant) {
  std::size_t size_needed = encoded_size(data.size(), variant) + 1;
  encoded.resize(offset + size_needed + 1);

  char* dest = encoded.data() + offset;
  char* got =
      sodium_bin2base64(dest, size_needed, (const unsigned char*)data.data(),
                        data.size(), variant);

  assert(got == dest);

  assert(0 == encoded.back());
  encoded.resize(encoded.size() - 1);
}

std::size_t base64::encoded_size(std::size_t input_length, const int variant) {
  return sodium_base64_ENCODED_LEN(input_length, variant);
}

maybe_string base64::decode(const std::string& encoded, const int variant) {
  std::string decoded;

  size_t decoded_len;
  decoded.resize(encoded.size());

  int got = sodium_base642bin((unsigned char*)decoded.data(), decoded.size(),
                              encoded.data(), encoded.size(), nullptr,
                              &decoded_len, nullptr, variant);

  if (0 != got) {
    CROW_LOG_INFO << "Failed to decode base64, got " << got << " after "
                  << decoded_len << " bytes from " << encoded;
    CROW_LOG_INFO << "decoded.size() " << decoded.size() << " encoded.size() "
                  << encoded.size();
    return std::nullopt;
  }

  decoded.resize(decoded_len);

  return decoded;
}
