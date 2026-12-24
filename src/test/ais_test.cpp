// Test basic AIS infrastructure for AIVDM NMEA and AIS bit handling.

#include <cstdint>
#include <string>
#include <vector>

#include "ais.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

using ::testing::ElementsAre;

namespace libais {
namespace {

// Returns the 6-bit value of one armored payload character.
unsigned int Unarmor(char c) {
  AisBitset bits;
  const char payload[] = {c, '\0'};
  EXPECT_EQ(AIS_OK, bits.ParseNmeaPayload(payload, 0));
  return bits.ToUnsignedInt(0, 6);
}

TEST(GetNthFieldTestEmpty, EmptyStrGetNthField) {
  const std::string line("");
  ASSERT_TRUE(GetNthField(line, 0, ",").empty());
  ASSERT_TRUE(GetNthField(line, 0, "yada").empty());
  ASSERT_TRUE(GetNthField(line, 1, ",").empty());
  ASSERT_TRUE(GetNthField(line, 1, "yada").empty());
}

// Test that GetNthField finds the correct field for single character fields.
TEST(GetNthFieldTest, FindCorrectFieldSimple) {
  const std::string line("a,b,c,d,e,f,g");

  ASSERT_EQ("a", GetNthField(line, 0, ","));
  ASSERT_EQ("b", GetNthField(line, 1, ","));
  ASSERT_EQ("c", GetNthField(line, 2, ","));
  ASSERT_EQ("d", GetNthField(line, 3, ","));
  ASSERT_EQ("e", GetNthField(line, 4, ","));
  ASSERT_EQ("f", GetNthField(line, 5, ","));
  ASSERT_EQ("g", GetNthField(line, 6, ","));
  ASSERT_EQ("", GetNthField(line, 7, ","));
  ASSERT_EQ("f", GetNthField(line, 5, ","));
  ASSERT_EQ("a,", GetNthField(line, 0, "b"));
  ASSERT_EQ(",g", GetNthField(line, 1, "f"));
  ASSERT_NE("a", GetNthField(line, 2, ","));
  ASSERT_NE("a", GetNthField(line, 1, "b"));
}

// Test some trickier strings.
TEST(GetNthFieldTest, FindMoreComplicated) {
  {
    const std::string line("");
    ASSERT_TRUE(GetNthField(line, 0, ",").empty());
    ASSERT_TRUE(GetNthField(line, 0, "yada").empty());
    ASSERT_TRUE(GetNthField(line, 1, ",").empty());
    ASSERT_TRUE(GetNthField(line, 1, "yada").empty());
  }

  {
    const std::string line("ab,cd,ef,gh");
    ASSERT_EQ("ab", GetNthField(line, 0, ","));
    ASSERT_EQ("cd", GetNthField(line, 1, ","));
    ASSERT_EQ("gh", GetNthField(line, 3, ","));
  }

  {
    const std::string line("ab,,,gh");
    ASSERT_EQ("ab", GetNthField(line, 0, ","));
    ASSERT_EQ("gh", GetNthField(line, 3, ","));
    ASSERT_EQ("", GetNthField(line, 2, ","));
  }

  {
    const std::string line(",yada,,");
    ASSERT_EQ("", GetNthField(line, 0, ","));
    ASSERT_EQ("yada", GetNthField(line, 1, ","));
    ASSERT_EQ("", GetNthField(line, 2, ","));
    ASSERT_EQ("", GetNthField(line, 3, ","));
  }
}

// Test that invalid indices return an empty string.
TEST(GetNthFieldTest, InvalidIndices) {
  const std::string line("a,b,c");
  ASSERT_TRUE(GetNthField(line, -1, ",").empty());
  ASSERT_TRUE(GetNthField(line, 4, ",").empty());
  ASSERT_TRUE(GetNthField(line, 13, ",").empty());
}

// Test cases where pad should return a valid number.
TEST(GetPadTest, SimpleFetch) {
  ASSERT_EQ(0, GetPad("!AIVDM,1,1,,A,100WhdhP0nJRdiFFHFvm??v00L12,0*13"));
  ASSERT_EQ(1, GetPad("!AIVDM,1,1,,A,g<0F8uc3551@0,1*56,raishub,1332549456"));
  ASSERT_EQ(2, GetPad("!AIVDM,2,2,4,A,000000000,2*20,raishub,1332547332"));
  ASSERT_EQ(4, GetPad("!AIVDM,1,1,,A,OtOf2G4D:9wNlqu?w@,4*6F,s21192"));
  ASSERT_EQ(5, GetPad("!AIVDM,1,1,,B,1?M37A5P089@wEN7KD1Khb5PhpL0,5*07"));
}

// Test pad failure cases.
TEST(GetPadTest, SurviveMalformed) {
  ASSERT_EQ(-1, GetPad(""));
  ASSERT_EQ(-1, GetPad("yada"));
  ASSERT_EQ(-1, GetPad(",,,,,,-1*13"));
  ASSERT_EQ(-1, GetPad(",,,,,,6*13"));
  ASSERT_EQ(-1, GetPad(",,,,,,16*13"));
}

// Test that removing the NMEA AIS armoring returns the correct numbers.
TEST(UnarmorTest, SpotCheck) {
  EXPECT_EQ(0, Unarmor('0'));
  EXPECT_EQ(1, Unarmor('1'));
  EXPECT_EQ(9, Unarmor('9'));
  EXPECT_EQ(10, Unarmor(':'));
  EXPECT_EQ(16, Unarmor('@'));
  EXPECT_EQ(17, Unarmor('A'));
  EXPECT_EQ(34, Unarmor('R'));
  EXPECT_EQ(39, Unarmor('W'));
  // X-_ are not used.
  EXPECT_EQ(40, Unarmor('`'));
  EXPECT_EQ(41, Unarmor('a'));
  EXPECT_EQ(63, Unarmor('w'));
  // x and above are not used.
}

TEST(UnarmorTest, RejectsCharactersOutsideTheAlphabet) {
  for (const char* payload : {"/", "X", "_", "x", "00X", "\xff"}) {
    AisBitset bits;
    EXPECT_EQ(AIS_ERR_BAD_NMEA_CHR, bits.ParseNmeaPayload(payload, 0));
    EXPECT_EQ(0, bits.GetNumChars());
  }
}

// Reads every start and length in the longest payload and compares each value
// to one built a bit at a time, to cover reads that straddle internal words.
TEST(BitsetReadTest, AllOffsetsAndLengths) {
  const std::string alphabet(
      "0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVW`abcdefghijklmnopqrstuvw");
  std::string payload;
  std::vector<int> expected_bits;
  for (size_t i = 0; i < MAX_BITS / 6; ++i) {
    const size_t value = (i * 37 + 11) % 64;
    payload += alphabet[value];
    for (int bit = 5; bit >= 0; --bit) {
      expected_bits.push_back((value >> bit) & 1);
    }
  }
  AisBitset bits;
  ASSERT_EQ(AIS_OK, bits.ParseNmeaPayload(payload.c_str(), 0));

  for (size_t len = 1; len <= 32; ++len) {
    for (size_t start = 0; start + len <= expected_bits.size(); ++start) {
      uint32_t expected = 0;
      for (size_t i = start; i < start + len; ++i) {
        expected = (expected << 1) | expected_bits[i];
      }
      int64_t expected_signed = expected;
      if (expected_bits[start] && len < 32) {
        expected_signed -= int64_t{1} << len;
      }

      if (start < static_cast<size_t>(bits.GetNumBits())) bits.SeekTo(start);
      ASSERT_EQ(expected, bits.ToUnsignedInt(start, len))
          << "start " << start << " len " << len;
      if (len < 32) {
        bits.SeekTo(start);
        ASSERT_EQ(expected_signed, bits.ToInt(start, len))
            << "start " << start << " len " << len;
      }
    }
  }
}

// A shorter payload must not see bits left over from a longer one.
TEST(BitsetReadTest, ParseClearsEarlierPayload) {
  AisBitset bits;
  ASSERT_EQ(AIS_OK, bits.ParseNmeaPayload("wwwwwwwwwwwwwwwwwwww", 0));
  ASSERT_EQ(AIS_OK, bits.ParseNmeaPayload("0", 0));
  EXPECT_EQ(0, bits.ToUnsignedInt(0, 6));
  EXPECT_EQ(AIS_OK, bits.ParseNmeaPayload("00000000000000000000", 0));
  EXPECT_EQ(0, bits.ToUnsignedInt(0, 32));
}

// Tests that parsing an input initializes the members correctly.
TEST(BitsetPositionTest, TestParse) {
  AisBitset bitset;
  bitset.ParseNmeaPayload("123456", 0);
  ASSERT_EQ(36, bitset.GetNumBits());
  ASSERT_EQ(6, bitset.GetNumChars());
  ASSERT_EQ(36, bitset.GetRemaining());
}

// Tests that read operation result in the correct number of remaining bits.
TEST(BitsetPositionTest, TestRead) {
  AisBitset bitset;
  bitset.ParseNmeaPayload("123456", 0);

  bitset.ToInt(0, 6);
  ASSERT_EQ(30, bitset.GetRemaining());

  bitset.ToUnsignedInt(6, 8);
  ASSERT_EQ(22, bitset.GetRemaining());

  bitset.ToString(14, 12);
  ASSERT_EQ(10, bitset.GetRemaining());
}

// Tests that absolute and relative positioning within the bitset work.
TEST(BitsetPositionTest, TestSeek) {
  AisBitset bitset;
  bitset.ParseNmeaPayload("123456", 0);

  bitset.SeekTo(10);
  ASSERT_EQ(26, bitset.GetRemaining());

  bitset.SeekRelative(10);
  ASSERT_EQ(16, bitset.GetRemaining());

  bitset.SeekRelative(-4);
  ASSERT_EQ(20, bitset.GetRemaining());
}

}  // namespace
}  // namespace libais
