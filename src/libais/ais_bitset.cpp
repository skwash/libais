#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>

#include "ais.h"

namespace libais {

AisBitset::AisBitset() : num_bits(0), num_chars(0), current_position(0) {}

AIS_STATUS AisBitset::ParseNmeaPayload(const char *nmea_payload, int pad) {
  assert(nmea_payload);
  assert(pad >= 0 && pad < 6);

  num_bits = 0;
  current_position = 0;
  std::memset(words_, 0, sizeof(words_));

  num_chars = strlen(nmea_payload);

  const size_t max_chars = MAX_BITS / 6;
  if (static_cast<size_t>(num_chars) > max_chars) {
#ifdef LIBAIS_DEBUG
    std::cerr << "ERROR: message longer than max allowed size (" << max_chars
              << "): found " << num_chars << " characters in "
              << nmea_payload << std::endl;
#endif
    num_chars = 0;  // Don't leave an impression that there are any valid chars.
    return AIS_ERR_MSG_TOO_LONG;
  }

  for (size_t idx = 0; idx < static_cast<size_t>(num_chars); idx++) {
    int const c = static_cast<int>(nmea_payload[idx]);
    if (c < 48 || c > 119 || (c >= 88 && c <= 95)) {
      // Make it clear that nothing valuable is in here.
      std::memset(words_, 0, sizeof(words_));
      num_chars = 0;
      return AIS_ERR_BAD_NMEA_CHR;
    }
    // Remove the armoring: '0'-'W' are 0-39 and '`'-'w' are 40-63.
    std::uint64_t const value = c < 88 ? c - 48 : c - 56;

    // Place the 6 bits, which may straddle two words.
    std::uint64_t const top = value << 58;
    size_t const word = idx * 6 / 64;
    size_t const shift = idx * 6 % 64;
    words_[word] |= top >> shift;
    if (shift > 58) words_[word + 1] |= top << (64 - shift);
  }

  num_bits = num_chars * 6 - pad;

  return AIS_OK;
}

const AisBitset& AisBitset::SeekRelative(int d) const {
  assert((current_position + d) >= 0 && (current_position + d) < num_bits);
  current_position += d;
  return *this;
}

const AisBitset& AisBitset::SeekTo(size_t pos) const {
  assert(pos < num_bits);
  current_position = pos;
  return *this;
}

bool AisBitset::operator[](size_t pos) const {
  // TODO(schwehr): Prefer to use num_bits (includes pad) for checking bounds.
  assert(pos < num_chars * 6);

  assert(current_position == pos);

  current_position = pos + 1;
  return Extract(pos, 1) != 0;
}

unsigned int AisBitset::ToUnsignedInt(const size_t start,
                                      const size_t len) const {
  assert(len <= 32);
  // TODO(schwehr): Prefer to use num_bits (includes pad) for checking bounds.
  assert(start + len <= num_chars * 6);

  assert(current_position == start);

  unsigned int const result = Extract(start, len);
  current_position = start + len;
  return result;
}

int AisBitset::ToInt(const size_t start, const size_t len)  const {
  assert(len <= 32);
  // TODO(schwehr): Prefer to use num_bits (includes pad) for checking bounds.
  assert(start + len <= num_chars * 6);

  assert(current_position == start);

  unsigned int const value = Extract(start, len);
  current_position = start + len;
  if (len == 0 || len >= 32) return static_cast<int>(value);
  // Two's complement: move the sign bit to the top, then shift it back down.
  return static_cast<int>(value << (32 - len)) >> (32 - len);
}

std::string AisBitset::ToString(const size_t start, const size_t len) const {
  assert(len % 6 == 0);
  // TODO(schwehr): Prefer to use num_bits (includes pad) for checking bounds.
  assert(start + len <= num_chars * 6);

  assert(current_position == start);

  const size_t num_char = len / 6;
  std::string result(num_char, '@');
  for (size_t char_idx = 0; char_idx < num_char; char_idx++) {
    const int char_num = ToUnsignedInt(start + char_idx*6, 6);
    result[char_idx] = bits_to_char_tbl_[char_num];
  }
  return result;
}

const AisPoint AisBitset::ToAisPoint(const size_t start,
                                     const size_t point_size) const {
  int lng_bits;
  int lat_bits;
  double divisor;
  switch (point_size) {
    case 35:
      lng_bits = 18;
      lat_bits = 17;
      divisor = 600.0;
      break;
    case 49:
      lng_bits = 25;
      lat_bits = 24;
      divisor = 60000.0;  // 1/1000th minute
      break;
    case 55:
      lng_bits = 28;
      lat_bits = 27;
      divisor = 600000.;
      break;
    default:
      std::cerr << "Unsupported point AIS size: " << point_size << std::endl;
      assert(false);
      return AisPoint(-1, -1);
  }
  double const lng_deg = ToInt(start, lng_bits);
  double const lat_deg = ToInt(start + lng_bits, lat_bits);
  return AisPoint(lng_deg / divisor, lat_deg / divisor);
}


// For decoding str bits inside of a binary message.
const char AisBitset::bits_to_char_tbl_[] = "@ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "[\\]^- !\"#$%&`()*+,-./0123456789:;<=>?";

}  // namespace libais
