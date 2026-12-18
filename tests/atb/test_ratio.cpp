// Copyright 2026 arthoolbox-c contributors
// SPDX-License-Identifier: Apache-2.0

#include "test_ratio.hpp"

#include <limits>
#include <tuple>

namespace atb {
namespace {

constexpr auto k_max = std::numeric_limits<atb_Ratio_elem_t>::max();
constexpr auto k_min = std::numeric_limits<atb_Ratio_elem_t>::min();

TEST(AtbRatioTest, Tof) {
  EXPECT_NEAR((float)0.333'333, atb_Ratio_Tof32({1, 3}), 1e-6);
  EXPECT_NEAR((double)0.666'666'666, atb_Ratio_Tof64({2, 3}), 1e-9);
}

TEST(AtbRatioDeathTest, Tof) {
  EXPECT_DEBUG_DEATH(atb_Ratio_Tof32(atb_Ratio{1, 0}), "ratio.den != 0");
  EXPECT_DEBUG_DEATH(atb_Ratio_Tof64(atb_Ratio{1, 0}), "ratio.den != 0");
}

TEST(AtbRatioTest, APPLY) {
  EXPECT_EQ((atb_Ratio_APPLY((atb_Ratio{2, 1}), 10)), 20);
  EXPECT_EQ((atb_Ratio_APPLY((atb_Ratio{1, 2}), 10)), 5);
  EXPECT_NEAR((atb_Ratio_APPLY((atb_Ratio{1, 10}), 0.5)), 0.05, 1e-9);

  {
    uint64_t v;

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64({0, 1}, 10, &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64({1, 1}, 10, &(v)));
    EXPECT_EQ(v, 10);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64({10, 1}, 10, &(v)));
    EXPECT_EQ(v, 100);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64({1, 10}, 10, &(v)));
    EXPECT_EQ(v, 1);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64({1, 20}, 10, &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64(
        {1, 2}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max() / 2);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64(
        {k_max, 1}, (std::numeric_limits<decltype(v)>::max() / k_max), &(v)));
    EXPECT_EQ(v, (std::numeric_limits<decltype(v)>::max() / k_max) * k_max);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u64(
        {2, 1}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u64(
        {k_max, 1}, (std::numeric_limits<decltype(v)>::max() / k_max) + 1,
        &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // Issue #5: multiply-first floor semantics with exact overflow detection.
    // floor(5 * 3 / 2) == 7 (divide-first would give floor(5 / 2) * 3 == 6).
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64({3, 2}, 5, &(v)));
    EXPECT_EQ(v, 7);

    // Issue #5 repro: floor(UINT64_MAX * 3 / 2) overflows uint64_t.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u64(
        {3, 2}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // floor(UINT64_MAX * 3 / 4) == 13835058055282163711 fits and must be
    // computed exactly (the old divide-first fallback returned
    // floor(UINT64_MAX / 4) * 3 == 13835058055282163709).
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64(
        {3, 4}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, 13835058055282163711ULL);

    // The true result (2^64) overflows uint64_t; the old divide-first
    // fallback computed floor(value / 2) * 3 == UINT64_MAX and returned true,
    // masking the overflow.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u64({3, 2}, 12297829382473034411ULL, &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // Largest value whose result still fits: floor(value * 3 / 2) ==
    // UINT64_MAX exactly.
    v = 0;
    EXPECT_TRUE(atb_Ratio_Apply_u64({3, 2}, 12297829382473034410ULL, &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // Non-reduced ratios must behave exactly like their reduced form.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64(
        {6, 8}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, 13835058055282163711ULL);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u64({6, 4}, 12297829382473034411ULL, &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // num/den near UINT32_MAX with value == UINT64_MAX.
    v = 0;
    EXPECT_TRUE(atb_Ratio_Apply_u64(
        {k_max, k_max}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    v = 0;
    EXPECT_TRUE(atb_Ratio_Apply_u64(
        {k_max - 1, k_max}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, 18446744069414584318ULL);

    v = 0;
    EXPECT_FALSE(atb_Ratio_Apply_u64(
        {k_max, k_max - 1}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, 0);

    // num == 0 and value == 0 always yield 0, whatever the other operand.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64(
        {0, k_max}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u64({k_max, 1}, 0, &(v)));
    EXPECT_EQ(v, 0);
  }

  {
    uint32_t v;

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32({0, 1}, 10, &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32({1, 1}, 10, &(v)));
    EXPECT_EQ(v, 10);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32({10, 1}, 10, &(v)));
    EXPECT_EQ(v, 100);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32({1, 10}, 10, &(v)));
    EXPECT_EQ(v, 1);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32({1, 20}, 10, &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32(
        {1, 2}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max() / 2);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32(
        {k_max, 1}, (std::numeric_limits<decltype(v)>::max() / k_max), &(v)));
    EXPECT_EQ(v, (std::numeric_limits<decltype(v)>::max() / k_max) * k_max);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u32(
        {2, 1}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u32(
        {k_max, 1}, (std::numeric_limits<decltype(v)>::max() / k_max) + 1,
        &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // Issue #5: floor(5 * 3 / 2) == 7 (multiply-first floor semantics).
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32({3, 2}, 5, &(v)));
    EXPECT_EQ(v, 7);

    // floor(UINT32_MAX * 3 / 4) == 3221225471 (the old divide-first fallback
    // returned floor(UINT32_MAX / 4) * 3 == 3221225469).
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32(
        {3, 4}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, 3221225471U);

    // The true result (4294967296) overflows uint32_t; the old divide-first
    // fallback returned floor(value / 2) * 3 == UINT32_MAX with success,
    // masking the overflow.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u32({3, 2}, 2863311531U, &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // value < den while value * num overflows uint32_t: the old divide-first
    // fallback computed (value / den) * num == 0 and returned true with
    // dest == 0. floor(3000000 * 2000000000 / 3000000000) == 2000000.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u32({2000000000U, 3000000000U}, 3000000, &(v)));
    EXPECT_EQ(v, 2000000);
  }

  {
    uint16_t v;

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16({0, 1}, 10, &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16({1, 1}, 10, &(v)));
    EXPECT_EQ(v, 10);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16({10, 1}, 10, &(v)));
    EXPECT_EQ(v, 100);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16({1, 10}, 10, &(v)));
    EXPECT_EQ(v, 1);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16({1, 20}, 10, &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16(
        {1, 2}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max() / 2);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16(
        {k_max, 1}, (std::numeric_limits<decltype(v)>::max() / k_max), &(v)));
    EXPECT_EQ(v, (std::numeric_limits<decltype(v)>::max() / k_max) * k_max);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u16(
        {2, 1}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u16(
        {k_max, 1}, (std::numeric_limits<decltype(v)>::max() / k_max) + 1,
        &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // Issue #5: floor(5 * 3 / 2) == 7 (multiply-first floor semantics).
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16({3, 2}, 5, &(v)));
    EXPECT_EQ(v, 7);

    // floor(UINT16_MAX * 3 / 2) == 98302 overflows uint16_t.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u16(
        {3, 2}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // floor(UINT16_MAX * 100000 / 200000) == 32767; the old divide-first
    // fallback computed (value / den) * num == 0 and returned true with
    // dest == 0.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u16(
        {100000, 200000}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, 32767);
  }

  {
    uint8_t v;

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8({0, 1}, 10, &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8({1, 1}, 10, &(v)));
    EXPECT_EQ(v, 10);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8({10, 1}, 10, &(v)));
    EXPECT_EQ(v, 100);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8({1, 10}, 10, &(v)));
    EXPECT_EQ(v, 1);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8({1, 20}, 10, &(v)));
    EXPECT_EQ(v, 0);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8(
        {1, 2}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max() / 2);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8(
        {k_max, 1}, (std::numeric_limits<decltype(v)>::max() / k_max), &(v)));
    EXPECT_EQ(v, (std::numeric_limits<decltype(v)>::max() / k_max) * k_max);

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u8(
        {2, 1}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u8(
        {k_max, 1}, (std::numeric_limits<decltype(v)>::max() / k_max) + 1,
        &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // Issue #5: floor(5 * 3 / 2) == 7 (multiply-first floor semantics).
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8({3, 2}, 5, &(v)));
    EXPECT_EQ(v, 7);

    // floor(UINT8_MAX * 3 / 2) == 382 overflows uint8_t.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_FALSE(atb_Ratio_Apply_u8(
        {3, 2}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, std::numeric_limits<decltype(v)>::max());

    // floor(UINT8_MAX * 20000000 / 40000000) == 127; the old divide-first
    // fallback computed (value / den) * num == 0 and returned true with
    // dest == 0.
    v = std::numeric_limits<decltype(v)>::max();
    EXPECT_TRUE(atb_Ratio_Apply_u8(
        {20000000, 40000000}, std::numeric_limits<decltype(v)>::max(), &(v)));
    EXPECT_EQ(v, 127);
  }
}

TEST(AtbRatioTest, Inv) {
  atb_Ratio inv;
  EXPECT_TRUE(atb_Ratio_Inv(atb_Ratio{2, 1}, &inv));
  EXPECT_EQ(inv, (atb_Ratio{1, 2}));

  EXPECT_TRUE(atb_Ratio_Inv(atb_Ratio{4, 3}, &inv));
  EXPECT_EQ(inv, (atb_Ratio{3, 4}));

  // Inverting a zero numerator would produce an invalid ratio (den == 0):
  // it fails and leaves dest unchanged
  inv = {1, 1};
  EXPECT_FALSE(atb_Ratio_Inv(atb_Ratio{0, 3}, &inv));
  EXPECT_EQ(inv, (atb_Ratio{1, 1}));

  EXPECT_TRUE(atb_Ratio_Inv(atb_Ratio{3, 0}, &inv));
  EXPECT_EQ(inv, (atb_Ratio{0, 3}));

  // Aliasing is OK
  inv = {2, 3};
  EXPECT_TRUE(atb_Ratio_Inv(inv, &inv));
  EXPECT_EQ(inv, (atb_Ratio{3, 2}));

  // Aliasing with a zero numerator fails and leaves dest unchanged
  inv = {0, 3};
  EXPECT_FALSE(atb_Ratio_Inv(inv, &inv));
  EXPECT_EQ(inv, (atb_Ratio{0, 3}));

  // Min/Max have no effects
  EXPECT_TRUE(atb_Ratio_Inv(atb_Ratio{k_max, 12}, &inv));
  EXPECT_EQ(inv, (atb_Ratio{12, k_max}));

  EXPECT_TRUE(atb_Ratio_Inv(atb_Ratio{12, k_min}, &inv));
  EXPECT_EQ(inv, (atb_Ratio{k_min, 12}));
}

TEST(AtbRatioDeathTest, Inv) {
  EXPECT_DEBUG_DEATH(atb_Ratio_Inv(atb_Ratio{1, 1}, nullptr), "dest != NULL");
}

TEST(AtbRatioTest, Reduce) {
  atb_Ratio res;
  EXPECT_TRUE(atb_Ratio_Reduce(atb_Ratio{1, 2}, &res));
  EXPECT_EQ((atb_Ratio{1, 2}), res);

  EXPECT_TRUE(atb_Ratio_Reduce(atb_Ratio{9, 12}, &res));
  EXPECT_EQ((atb_Ratio{3, 4}), res);

  EXPECT_TRUE(atb_Ratio_Reduce(atb_Ratio{2, 4}, &res));
  EXPECT_EQ((atb_Ratio{1, 2}), res);

  EXPECT_TRUE(atb_Ratio_Reduce(atb_Ratio{3000, 6000}, &res));
  EXPECT_EQ((atb_Ratio{1, 2}), res);

  EXPECT_TRUE(atb_Ratio_Reduce(atb_Ratio{4, 4}, &res));
  EXPECT_NE((atb_Ratio{1, 2}), res);

  // Test with 0
  EXPECT_TRUE(atb_Ratio_Reduce(atb_Ratio{0, 4}, &res));
  EXPECT_EQ((atb_Ratio{0, 4}), res);

  EXPECT_TRUE(atb_Ratio_Reduce(atb_Ratio{4, 0}, &res));
  EXPECT_EQ((atb_Ratio{4, 0}), res);

  EXPECT_TRUE(atb_Ratio_Reduce(atb_Ratio{0, 0}, &res));
  EXPECT_EQ((atb_Ratio{0, 0}), res);
}

TEST(AtbRatioDeathTest, Reduce) {
  EXPECT_DEBUG_DEATH(atb_Ratio_Reduce(atb_Ratio{1, 1}, nullptr),
                     "dest != NULL");
}

TEST(AtbRatioTest, Add) {
  atb_Ratio res;

  // Nominal tests (results are reduced)
  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Add(atb_Ratio{1, 2}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Add(atb_Ratio{2, 4}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Add(atb_Ratio{3, 1}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{7, 2}));

  // Failure
  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Add(atb_Ratio{1, 2}, atb_Ratio{k_max, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Add(atb_Ratio{1, 2}, atb_Ratio{2, k_max}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Add(atb_Ratio{k_max, 2}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Add(atb_Ratio{2, k_max}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  // Aliasing
  res = {0, 1};
  EXPECT_TRUE(atb_Ratio_Add(res, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 2}));

  res = {10, 5};
  EXPECT_TRUE(atb_Ratio_Add(atb_Ratio{1, 2}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{5, 2}));

  res = {10, 5};
  EXPECT_FALSE(atb_Ratio_Add(atb_Ratio{k_max, 2}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{10, 5}));

  // .den = 0
  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Add(atb_Ratio{2, 0}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{4, 0}));

  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Add(atb_Ratio{2, 5}, atb_Ratio{10, 0}, &res));
  EXPECT_EQ(res, (atb_Ratio{50, 0}));

  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Add(atb_Ratio{1, 1}, atb_Ratio{0, 10}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {1, 1};
  EXPECT_FALSE(atb_Ratio_Add(atb_Ratio{1, k_max}, atb_Ratio{0, 10}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));
}

TEST(AtbRatioDeathTest, Add) {
  EXPECT_DEBUG_DEATH(atb_Ratio_Add(atb_Ratio{1, 1}, atb_Ratio{1, 1}, nullptr),
                     "dest != NULL");

  EXPECT_DEBUG_DEATH(
      atb_Ratio_Add(atb_Ratio{k_max, 1}, atb_Ratio{1, 1}, nullptr),
      "dest != NULL");
}

TEST(AtbRatioTest, Sub) {
  atb_Ratio res;

  // Nominal tests
  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Sub(atb_Ratio{1, 2}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 2}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Sub(atb_Ratio{2, 4}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 8}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Sub(atb_Ratio{3, 1}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{5, 2}));

  // // Failure
  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Sub(atb_Ratio{k_min, 2}, atb_Ratio{k_max, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Sub(atb_Ratio{1, 2}, atb_Ratio{2, k_max}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Sub(atb_Ratio{2, k_max}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  // Aliasing
  res = {0, 1};
  EXPECT_TRUE(atb_Ratio_Sub(atb_Ratio{1, 2}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 2}));

  res = {10, 5};
  EXPECT_TRUE(atb_Ratio_Sub(res, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{3, 2}));

  res = {10, 5};
  EXPECT_FALSE(atb_Ratio_Sub(atb_Ratio{k_max, k_max}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{10, 5}));

  // .den = 0
  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Sub(atb_Ratio{2, 0}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{4, 0}));

  res = {1, 1};
  EXPECT_FALSE(atb_Ratio_Sub(atb_Ratio{2, 5}, atb_Ratio{10, 0}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Sub(atb_Ratio{1, 1}, atb_Ratio{0, 10}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {1, 1};
  EXPECT_FALSE(atb_Ratio_Sub(atb_Ratio{1, k_max}, atb_Ratio{0, 10}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));
}

TEST(AtbRatioDeathTest, Sub) {
  EXPECT_DEBUG_DEATH(atb_Ratio_Sub(atb_Ratio{1, 1}, atb_Ratio{1, 1}, nullptr),
                     "dest != NULL");

  EXPECT_DEBUG_DEATH(
      atb_Ratio_Sub(atb_Ratio{k_min, 1}, atb_Ratio{k_max, 1}, nullptr),
      "dest != NULL");
}

TEST(AtbRatioTest, Mul) {
  atb_Ratio res;

  // Nominal tests
  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Mul({1, 2}, {1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 4}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Mul({2, 4}, {1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 4}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Mul({3, 1}, {1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{3, 2}));

  // Failure
  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Mul(atb_Ratio{k_max, 2}, atb_Ratio{k_max, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Mul(atb_Ratio{1, 2}, atb_Ratio{2, k_max}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Mul(atb_Ratio{2, k_max}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  // Aliasing
  res = {0, 1};
  EXPECT_TRUE(atb_Ratio_Mul(atb_Ratio{1, 2}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 2}));

  res = {10, 5};
  EXPECT_TRUE(atb_Ratio_Mul(res, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {10, 5};
  EXPECT_FALSE(atb_Ratio_Mul(atb_Ratio{k_max, k_max}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{10, 5}));

  // .den = 0
  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Mul(atb_Ratio{2, 0}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{2, 0}));

  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Mul(atb_Ratio{2, 5}, atb_Ratio{10, 0}, &res));
  EXPECT_EQ(res, (atb_Ratio{20, 0}));

  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Mul(atb_Ratio{1, 1}, atb_Ratio{0, 10}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 10}));

  res = {1, 1};
  EXPECT_FALSE(atb_Ratio_Mul(atb_Ratio{1, k_max}, atb_Ratio{0, 10}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));
}

TEST(AtbRatioDeathTest, Mul) {
  EXPECT_DEBUG_DEATH(atb_Ratio_Mul(atb_Ratio{1, 1}, atb_Ratio{1, 1}, nullptr),
                     "dest != NULL");

  EXPECT_DEBUG_DEATH(
      atb_Ratio_Mul(atb_Ratio{k_max, 1}, atb_Ratio{2, 1}, nullptr),
      "dest != NULL");
}

TEST(AtbRatioTest, Div) {
  atb_Ratio res;

  // Nominal tests
  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Div({1, 2}, {1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Div({2, 4}, {1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Div({3, 1}, {1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{6, 1}));

  // Failure
  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Div(atb_Ratio{k_max, 2}, atb_Ratio{k_max, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Div(atb_Ratio{300, 2}, atb_Ratio{2, k_max}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  res = {0, 0};
  EXPECT_FALSE(atb_Ratio_Div(atb_Ratio{2, k_max}, atb_Ratio{40, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 0}));

  // Aliasing
  res = {1, 2};
  EXPECT_TRUE(atb_Ratio_Div(atb_Ratio{1, 2}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  // Aliasing with a zero numerator on rhs fails and leaves dest unchanged
  res = {0, 1};
  EXPECT_FALSE(atb_Ratio_Div(atb_Ratio{1, 2}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 1}));

  res = {10, 5};
  EXPECT_TRUE(atb_Ratio_Div(res, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{4, 1}));

  res = {10, 5};
  EXPECT_FALSE(atb_Ratio_Div(atb_Ratio{k_max, k_max}, res, &res));
  EXPECT_EQ(res, (atb_Ratio{10, 5}));

  // .den = 0
  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Div(atb_Ratio{2, 0}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{4, 0}));

  res = {1, 1};
  EXPECT_TRUE(atb_Ratio_Div(atb_Ratio{2, 5}, atb_Ratio{10, 0}, &res));
  EXPECT_EQ(res, (atb_Ratio{0, 50}));

  // Dividing by a zero numerator would produce an invalid ratio (den == 0):
  // it fails and leaves dest unchanged
  res = {1, 1};
  EXPECT_FALSE(atb_Ratio_Div(atb_Ratio{1, 1}, atb_Ratio{0, 10}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {1, 1};
  EXPECT_FALSE(atb_Ratio_Div(atb_Ratio{1, k_max}, atb_Ratio{10, 0}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));
}

TEST(AtbRatioDeathTest, Div) {
  EXPECT_DEBUG_DEATH(atb_Ratio_Div(atb_Ratio{1, 1}, atb_Ratio{1, 1}, nullptr),
                     "dest != NULL");

  EXPECT_DEBUG_DEATH(
      atb_Ratio_Div(atb_Ratio{2, 1}, atb_Ratio{2, k_max}, nullptr),
      "dest != NULL");
}

TEST(AtbRatioTest, ReducedResults) {
  atb_Ratio res;

  // Add/Sub/Mul/Div store reduced (normalized) results
  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Add(atb_Ratio{1, 2}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Sub(atb_Ratio{3, 4}, atb_Ratio{1, 4}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 2}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Mul(atb_Ratio{2, 4}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 4}));

  res = {0, 0};
  EXPECT_TRUE(atb_Ratio_Div(atb_Ratio{1, 2}, atb_Ratio{1, 2}, &res));
  EXPECT_EQ(res, (atb_Ratio{1, 1}));
}

TEST(AtbRatioTest, RepeatedOperationsDontOverflowPrematurely) {
  // Adding then subtracting the same ratio keeps the mathematical value
  // bounded (1/2), so the representation must stay reduced and never
  // overflow, no matter how many times the operation is repeated.
  {
    atb_Ratio acc{1, 2};
    for (int i = 0; i < 1000; ++i) {
      ASSERT_TRUE(atb_Ratio_Add(acc, atb_Ratio{1, 3}, &acc));
      EXPECT_EQ(acc, (atb_Ratio{5, 6}));
      ASSERT_TRUE(atb_Ratio_Sub(acc, atb_Ratio{1, 3}, &acc));
      EXPECT_EQ(acc, (atb_Ratio{1, 2}));
    }
  }

  // Same idea with Mul: multiplying by 2/3 then 3/2 keeps the value at 1.
  {
    atb_Ratio acc{1, 1};
    for (int i = 0; i < 1000; ++i) {
      ASSERT_TRUE(atb_Ratio_Mul(acc, atb_Ratio{2, 3}, &acc));
      EXPECT_EQ(acc, (atb_Ratio{2, 3}));
      ASSERT_TRUE(atb_Ratio_Mul(acc, atb_Ratio{3, 2}, &acc));
      EXPECT_EQ(acc, (atb_Ratio{1, 1}));
    }
  }
}

TEST(AtbRatioTest, Comparisons) {
  int cmp;

  // TESTS EQ
  for (auto [lhs, rhs] : std::array{
           std::array{atb_Ratio{1, 2}, atb_Ratio{1, 2}},
           std::array{atb_Ratio{1, 2}, atb_Ratio{2, 4}},
           std::array{atb_Ratio{2, 4}, atb_Ratio{10, 20}},
           std::array{atb_Ratio{k_max, k_max}, atb_Ratio{k_max, k_max}},
           std::array{atb_Ratio{k_max, k_max}, atb_Ratio{1, 1}},
           std::array{atb_Ratio{k_max, k_max}, atb_Ratio{4, 4}},
       }) {
    SCOPED_TRACE(ToString(NVALUE(lhs), NVALUE(rhs)));

    cmp = K_ATB_CMP_GREATER;
    EXPECT_TRUE(atb_Ratio_Compare(lhs, rhs, &cmp));
    EXPECT_EQ(K_ATB_CMP_EQUAL, cmp);
    EXPECT_TRUE(atb_Ratio_Eq(lhs, rhs));
    EXPECT_FALSE(atb_Ratio_Ne(lhs, rhs));

    EXPECT_TRUE(atb_Ratio_Ge(lhs, rhs));
    EXPECT_TRUE(atb_Ratio_Le(lhs, rhs));
  }

  // TESTS NE
  for (auto [lhs, rhs] : std::array{
           std::array{atb_Ratio{1, 2}, atb_Ratio{1, 3}},
           std::array{atb_Ratio{394, 2}, atb_Ratio{2, 4}},
           std::array{atb_Ratio{0, k_max}, atb_Ratio{1, 5}},
       }) {
    SCOPED_TRACE(ToString(NVALUE(lhs), NVALUE(rhs)));

    cmp = K_ATB_CMP_EQUAL;
    EXPECT_TRUE(atb_Ratio_Compare(lhs, rhs, &cmp));
    EXPECT_NE(K_ATB_CMP_EQUAL, cmp);

    EXPECT_FALSE(atb_Ratio_Eq(lhs, rhs));
    EXPECT_TRUE(atb_Ratio_Ne(lhs, rhs));
  }

  // TESTS GREATER
  for (auto [lhs, rhs] : std::array{
           std::array{atb_Ratio{3, 2}, atb_Ratio{1, 2}},
           std::array{atb_Ratio{3, 4}, atb_Ratio{1, 2}},
           std::array{atb_Ratio{3, 2}, atb_Ratio{k_max, k_max}},
       }) {
    SCOPED_TRACE(ToString(NVALUE(lhs), NVALUE(rhs)));

    EXPECT_FALSE(atb_Ratio_Eq(lhs, rhs));
    EXPECT_TRUE(atb_Ratio_Ne(lhs, rhs));

    cmp = K_ATB_CMP_EQUAL;
    EXPECT_TRUE(atb_Ratio_Compare(lhs, rhs, &cmp));
    EXPECT_EQ(K_ATB_CMP_GREATER, cmp);
    EXPECT_TRUE(atb_Ratio_Ge(lhs, rhs));
    EXPECT_TRUE(atb_Ratio_Gt(lhs, rhs));

    EXPECT_FALSE(atb_Ratio_Le(lhs, rhs));
    EXPECT_FALSE(atb_Ratio_Lt(lhs, rhs));
  }

  // TESTS LESS
  for (auto [lhs, rhs] : std::array{
           std::array{atb_Ratio{1, 2}, atb_Ratio{3, 2}},
           std::array{atb_Ratio{1, 2}, atb_Ratio{3, 4}},
           std::array{atb_Ratio{1, 2}, atb_Ratio{k_max, k_max}},
           std::array{atb_Ratio{0, 2}, atb_Ratio{1, 5}},
           std::array{atb_Ratio{0, k_max}, atb_Ratio{1, 5}},
       }) {
    SCOPED_TRACE(ToString(NVALUE(lhs), NVALUE(rhs)));

    EXPECT_FALSE(atb_Ratio_Eq(lhs, rhs));
    EXPECT_TRUE(atb_Ratio_Ne(lhs, rhs));

    cmp = K_ATB_CMP_EQUAL;
    EXPECT_TRUE(atb_Ratio_Compare(lhs, rhs, &cmp));
    EXPECT_EQ(K_ATB_CMP_LESS, cmp);
    EXPECT_TRUE(atb_Ratio_Le(lhs, rhs));
    EXPECT_TRUE(atb_Ratio_Lt(lhs, rhs));

    EXPECT_FALSE(atb_Ratio_Ge(lhs, rhs));
    EXPECT_FALSE(atb_Ratio_Gt(lhs, rhs));
  }

  // Cross-multiplying in 64 bits never overflows: cases that used to fail
  // (routed through Div) are now compared exactly
  for (auto [lhs, rhs, expected] : std::array{
           std::tuple{atb_Ratio{k_max, 2}, atb_Ratio{2, k_max},
                      K_ATB_CMP_GREATER},
           std::tuple{atb_Ratio{k_max, 2}, atb_Ratio{k_min, k_max},
                      K_ATB_CMP_GREATER},
           std::tuple{atb_Ratio{k_min, k_max}, atb_Ratio{k_max, 2},
                      K_ATB_CMP_LESS},
           std::tuple{atb_Ratio{k_max, k_max - 1},
                      atb_Ratio{k_max - 1, k_max - 2}, K_ATB_CMP_LESS},
       }) {
    SCOPED_TRACE(ToString(NVALUE(lhs), NVALUE(rhs)));

    cmp = 20;
    EXPECT_TRUE(atb_Ratio_Compare(lhs, rhs, &cmp));
    EXPECT_EQ(expected, cmp);

    EXPECT_EQ(expected == K_ATB_CMP_EQUAL, atb_Ratio_Eq(lhs, rhs));
    EXPECT_EQ(expected != K_ATB_CMP_EQUAL, atb_Ratio_Ne(lhs, rhs));
    EXPECT_EQ(expected != K_ATB_CMP_GREATER, atb_Ratio_Le(lhs, rhs));
    EXPECT_EQ(expected == K_ATB_CMP_LESS, atb_Ratio_Lt(lhs, rhs));
    EXPECT_EQ(expected != K_ATB_CMP_LESS, atb_Ratio_Ge(lhs, rhs));
    EXPECT_EQ(expected == K_ATB_CMP_GREATER, atb_Ratio_Gt(lhs, rhs));
  }

  // TESTS ZERO NUMERATORS: comparing against zero is well defined (it doesn't
  // go through Inv/Div, which reject zero numerators)
  for (auto [lhs, rhs, expected] : std::array{
           std::tuple{atb_Ratio{0, k_max}, atb_Ratio{0, 1}, K_ATB_CMP_EQUAL},
           std::tuple{atb_Ratio{0, k_max}, atb_Ratio{0, 5}, K_ATB_CMP_EQUAL},
           std::tuple{atb_Ratio{1, 5}, atb_Ratio{0, 2}, K_ATB_CMP_GREATER},
           std::tuple{atb_Ratio{1, 5}, atb_Ratio{0, k_max}, K_ATB_CMP_GREATER},
       }) {
    SCOPED_TRACE(ToString(NVALUE(lhs), NVALUE(rhs)));

    cmp = 20;
    EXPECT_TRUE(atb_Ratio_Compare(lhs, rhs, &cmp));
    EXPECT_EQ(expected, cmp);

    EXPECT_EQ(expected == K_ATB_CMP_EQUAL, atb_Ratio_Eq(lhs, rhs));
    EXPECT_EQ(expected != K_ATB_CMP_EQUAL, atb_Ratio_Ne(lhs, rhs));
    EXPECT_EQ(expected != K_ATB_CMP_GREATER, atb_Ratio_Le(lhs, rhs));
    EXPECT_EQ(expected == K_ATB_CMP_LESS, atb_Ratio_Lt(lhs, rhs));
    EXPECT_EQ(expected != K_ATB_CMP_LESS, atb_Ratio_Ge(lhs, rhs));
    EXPECT_EQ(expected == K_ATB_CMP_GREATER, atb_Ratio_Gt(lhs, rhs));
  }
}

TEST(AtbRatioDeathTest, Comparisons) {
  EXPECT_DEBUG_DEATH(
      atb_Ratio_Compare(atb_Ratio{1, 1}, atb_Ratio{1, 1}, nullptr),
      "dest != NULL");

  EXPECT_DEBUG_DEATH(atb_Ratio_Compare(atb_Ratio{k_max, k_max},
                                       atb_Ratio{k_max, k_min}, nullptr),
                     "dest != NULL");
}

} // namespace

} // namespace atb

auto operator<<(std::ostream &os, atb_Ratio ratio) -> std::ostream & {
  return os << "Ratio{" << ratio.num << ", " << ratio.den << "}";
}
