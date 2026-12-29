#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <new>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <doctest/doctest.h>
#include <rapidobj/rapidobj.hpp>

bool operator==(const rapidobj::Index& lhs, const rapidobj::Index& rhs) noexcept
{
    return lhs.position_index == rhs.position_index && lhs.texcoord_index == rhs.texcoord_index &&
           lhs.normal_index == rhs.normal_index;
}

bool operator==(rapidobj::detail::OffsetFlags lhs, const rapidobj::detail::ApplyOffset& rhs) noexcept
{
    return lhs == static_cast<rapidobj::detail::OffsetFlags>(rhs);
}

using namespace rapidobj;
using namespace rapidobj::detail;

static const auto kAllowPosition           = static_cast<OffsetFlags>(ApplyOffset::Position);
static const auto kAllowPositionAndTexture = static_cast<OffsetFlags>(ApplyOffset::Position | ApplyOffset::Texcoord);
static const auto kAllowAll                = static_cast<OffsetFlags>(ApplyOffset::All);

TEST_CASE("rapidobj::detail::ParseReals")
{
    auto floats = std::array<float, 3>{};

    {
        auto count = ParseReals("1.0", 3, floats.data());

        CHECK(count == 1);
        CHECK(floats[0] == 1.0f);
    }

    {
        auto count = ParseReals(" 1.0", 3, floats.data());

        CHECK(count == 1);
        CHECK(floats[0] == 1.0f);
    }

    {
        auto count = ParseReals("1.0 ", 3, floats.data());

        CHECK(count == 1);
        CHECK(floats[0] == 1.0f);
    }

    {
        auto count = ParseReals(" 1.0 ", 3, floats.data());

        CHECK(count == 1);
        CHECK(floats[0] == 1.0f);
    }

    {
        auto count = ParseReals("1.0 2.0", 3, floats.data());

        CHECK(count == 2);
        CHECK(floats[0] == 1.0f);
        CHECK(floats[1] == 2.0f);
    }

    {
        auto count = ParseReals("1.0 2.0 3.0", 3, floats.data());

        CHECK(count == 3);
        CHECK(floats[0] == 1.0f);
        CHECK(floats[1] == 2.0f);
        CHECK(floats[2] == 3.0f);
    }

    {
        auto count = ParseReals("1.0 2.0 3.0 4.0", 3, floats.data());

        CHECK(count == 0);
    }

    {
        auto count = ParseReals("", 3, floats.data());

        CHECK(count == 0);
    }

    {
        auto count = ParseReals("  ", 3, floats.data());

        CHECK(count == 0);
    }

    {
        auto count = ParseReals("?", 3, floats.data());

        CHECK(count == 0);
    }

    {
        auto count = ParseReals("?5.0", 3, floats.data());

        CHECK(count == 0);
    }

    {
        auto count = ParseReals("5.0?", 3, floats.data());

        CHECK(count == 0);
    }

    {
        auto count = ParseReals("5.?0", 3, floats.data());

        CHECK(count == 0);
    }

    {
        auto count = ParseReals("5.0 ?", 3, floats.data());

        CHECK(count == 0);
    }
}

TEST_CASE("rapidobj::detail::ParseFace")
{
    auto indices = Buffer<Index>();
    auto flags   = Buffer<OffsetFlags>();

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1 2 3", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, -1, -1 });
        CHECK(indices.data()[1] == Index{ 1, -1, -1 });
        CHECK(indices.data()[2] == Index{ 2, -1, -1 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1 2 3 4", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 4);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, -1, -1 });
        CHECK(indices.data()[1] == Index{ 1, -1, -1 });
        CHECK(indices.data()[2] == Index{ 2, -1, -1 });
        CHECK(indices.data()[3] == Index{ 3, -1, -1 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
        CHECK(flags.data()[3] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace(
            "1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32 33 34 35 36 37 38 "
            "39 40 41 42 43 44 45 46 47 48 49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64 65 66 67 68 69 70 71 72 73 "
            "74 75 76 77 78 79 80 81 82 83 84 85 86 87 88 89 90 91 92 93 94 95 96 97 98 99 100 101 102 103 104 105 106 "
            "107 108 109 110 111 112 113 114 115 116 117 118 119 120 121 122 123 124 125 126 127 128 129 130 131 132 "
            "133 134 135 136 137 138 139 140 141 142 143 144 145 146 147 148 149 150 151 152 153 154 155 156 157 158 "
            "159 160 161 162 163 164 165 166 167 168 169 170 171 172 173 174 175 176 177 178 179 180 181 182 183 184 "
            "185 186 187 188 189 190 191 192 193 194 195 196 197 198 199 200 201 202 203 204 205 206 207 208 209 210 "
            "211 212 213 214 215 216 217 218 219 220 221 222 223 224 225 226 227 228 229 230 231 232 233 234 235 236 "
            "237 238 239 240 241 242 243 244 245 246 247 248 249 250 251 252 253 254 255",
            0,
            0,
            0,
            3,
            255,
            kAllowAll,
            &indices,
            &flags);

        CHECK(count == 255);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, -1, -1 });
        CHECK(indices.data()[254] == Index{ 254, -1, -1 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[254] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-42 -43 -44", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -42, -1, -1 });
        CHECK(indices.data()[1] == Index{ -43, -1, -1 });
        CHECK(indices.data()[2] == Index{ -44, -1, -1 });

        CHECK(flags.data()[0] == ApplyOffset::Position);
        CHECK(flags.data()[1] == ApplyOffset::Position);
        CHECK(flags.data()[2] == ApplyOffset::Position);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-42 -43 -44", 42, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, -1, -1 });
        CHECK(indices.data()[1] == Index{ -1, -1, -1 });
        CHECK(indices.data()[2] == Index{ -2, -1, -1 });

        CHECK(flags.data()[0] == ApplyOffset::Position);
        CHECK(flags.data()[1] == ApplyOffset::Position);
        CHECK(flags.data()[2] == ApplyOffset::Position);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace(" 42   43\t44  ", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 41, -1, -1 });
        CHECK(indices.data()[1] == Index{ 42, -1, -1 });
        CHECK(indices.data()[2] == Index{ 43, -1, -1 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1\t1\t1", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, -1, -1 });
        CHECK(indices.data()[1] == Index{ 0, -1, -1 });
        CHECK(indices.data()[2] == Index{ 0, -1, -1 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("42/43 44/45 46/47", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 41, 42, -1 });
        CHECK(indices.data()[1] == Index{ 43, 44, -1 });
        CHECK(indices.data()[2] == Index{ 45, 46, -1 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("42/43 44/45 46/47 48/49", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 4);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 41, 42, -1 });
        CHECK(indices.data()[1] == Index{ 43, 44, -1 });
        CHECK(indices.data()[2] == Index{ 45, 46, -1 });
        CHECK(indices.data()[3] == Index{ 47, 48, -1 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
        CHECK(flags.data()[3] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-42/42 1/1 2/2", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -42, 41, -1 });
        CHECK(indices.data()[1] == Index{ 0, 0, -1 });
        CHECK(indices.data()[2] == Index{ 1, 1, -1 });

        CHECK(flags.data()[0] == ApplyOffset::Position);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("42/-42 1/-1 2/-2", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 41, -42, -1 });
        CHECK(indices.data()[1] == Index{ 0, -1, -1 });
        CHECK(indices.data()[2] == Index{ 1, -2, -1 });

        CHECK(flags.data()[0] == ApplyOffset::Texcoord);
        CHECK(flags.data()[1] == ApplyOffset::Texcoord);
        CHECK(flags.data()[2] == ApplyOffset::Texcoord);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-42/-42 -43/-43 -44/-44", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -42, -42, -1 });
        CHECK(indices.data()[1] == Index{ -43, -43, -1 });
        CHECK(indices.data()[2] == Index{ -44, -44, -1 });

        CHECK(flags.data()[0] == (ApplyOffset::Position | ApplyOffset::Texcoord));
        CHECK(flags.data()[1] == (ApplyOffset::Position | ApplyOffset::Texcoord));
        CHECK(flags.data()[2] == (ApplyOffset::Position | ApplyOffset::Texcoord));
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1/2/3 4/5/6 7/8/9", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, 1, 2 });
        CHECK(indices.data()[1] == Index{ 3, 4, 5 });
        CHECK(indices.data()[2] == Index{ 6, 7, 8 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1/2/3 4/5/6 7/8/9 10/11/12", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 4);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, 1, 2 });
        CHECK(indices.data()[1] == Index{ 3, 4, 5 });
        CHECK(indices.data()[2] == Index{ 6, 7, 8 });
        CHECK(indices.data()[3] == Index{ 9, 10, 11 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
        CHECK(flags.data()[3] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1/2/-1 3/4/-2 5/6/-3", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, 1, -1 });
        CHECK(indices.data()[1] == Index{ 2, 3, -2 });
        CHECK(indices.data()[2] == Index{ 4, 5, -3 });

        CHECK(flags.data()[0] == ApplyOffset::Normal);
        CHECK(flags.data()[1] == ApplyOffset::Normal);
        CHECK(flags.data()[2] == ApplyOffset::Normal);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1/-2/3 4/-5/6 7/-8/9", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 0, -2, 2 });
        CHECK(indices.data()[1] == Index{ 3, -5, 5 });
        CHECK(indices.data()[2] == Index{ 6, -8, 8 });

        CHECK(flags.data()[0] == ApplyOffset::Texcoord);
        CHECK(flags.data()[1] == ApplyOffset::Texcoord);
        CHECK(flags.data()[2] == ApplyOffset::Texcoord);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("2/-3/-4 5/-6/-7 8/-9/-10", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 1, -3, -4 });
        CHECK(indices.data()[1] == Index{ 4, -6, -7 });
        CHECK(indices.data()[2] == Index{ 7, -9, -10 });

        CHECK(flags.data()[0] == (ApplyOffset::Texcoord | ApplyOffset::Normal));
        CHECK(flags.data()[1] == (ApplyOffset::Texcoord | ApplyOffset::Normal));
        CHECK(flags.data()[2] == (ApplyOffset::Texcoord | ApplyOffset::Normal));
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("\t-2/3/4\t-5/6/7\t-8/9/9\t", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -2, 2, 3 });
        CHECK(indices.data()[1] == Index{ -5, 5, 6 });
        CHECK(indices.data()[2] == Index{ -8, 8, 8 });

        CHECK(flags.data()[0] == ApplyOffset::Position);
        CHECK(flags.data()[1] == ApplyOffset::Position);
        CHECK(flags.data()[2] == ApplyOffset::Position);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-2/3/-4   -5/6/-7   -8/9/-9", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -2, 2, -4 });
        CHECK(indices.data()[1] == Index{ -5, 5, -7 });
        CHECK(indices.data()[2] == Index{ -8, 8, -9 });

        CHECK(flags.data()[0] == (ApplyOffset::Position | ApplyOffset::Normal));
        CHECK(flags.data()[1] == (ApplyOffset::Position | ApplyOffset::Normal));
        CHECK(flags.data()[2] == (ApplyOffset::Position | ApplyOffset::Normal));
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-2/-3/4 -5/-6/7 -8/-9/10", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -2, -3, 3 });
        CHECK(indices.data()[1] == Index{ -5, -6, 6 });
        CHECK(indices.data()[2] == Index{ -8, -9, 9 });

        CHECK(flags.data()[0] == (ApplyOffset::Position | ApplyOffset::Texcoord));
        CHECK(flags.data()[1] == (ApplyOffset::Position | ApplyOffset::Texcoord));
        CHECK(flags.data()[2] == (ApplyOffset::Position | ApplyOffset::Texcoord));
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-2/-3/-4 -5/-6/-7 -8/-9/-1", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -2, -3, -4 });
        CHECK(indices.data()[1] == Index{ -5, -6, -7 });
        CHECK(indices.data()[2] == Index{ -8, -9, -1 });

        CHECK(flags.data()[0] == (ApplyOffset::Position | ApplyOffset::Texcoord | ApplyOffset::Normal));
        CHECK(flags.data()[1] == (ApplyOffset::Position | ApplyOffset::Texcoord | ApplyOffset::Normal));
        CHECK(flags.data()[2] == (ApplyOffset::Position | ApplyOffset::Texcoord | ApplyOffset::Normal));
    }

    SUBCASE("")
    {
        auto [count, ec] =
            ParseFace("-12/-13/-14 -15/-16/-17 -18/-19/-11", 10, 10, 10, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -2, -3, -4 });
        CHECK(indices.data()[1] == Index{ -5, -6, -7 });
        CHECK(indices.data()[2] == Index{ -8, -9, -1 });

        CHECK(flags.data()[0] == (ApplyOffset::Position | ApplyOffset::Texcoord | ApplyOffset::Normal));
        CHECK(flags.data()[1] == (ApplyOffset::Position | ApplyOffset::Texcoord | ApplyOffset::Normal));
        CHECK(flags.data()[2] == (ApplyOffset::Position | ApplyOffset::Texcoord | ApplyOffset::Normal));
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("2//3 4//5 6//7", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 1, -1, 2 });
        CHECK(indices.data()[1] == Index{ 3, -1, 4 });
        CHECK(indices.data()[2] == Index{ 5, -1, 6 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("2//3 4//5 6//7 8//9", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 4);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 1, -1, 2 });
        CHECK(indices.data()[1] == Index{ 3, -1, 4 });
        CHECK(indices.data()[2] == Index{ 5, -1, 6 });
        CHECK(indices.data()[3] == Index{ 7, -1, 8 });

        CHECK(flags.data()[0] == ApplyOffset::None);
        CHECK(flags.data()[1] == ApplyOffset::None);
        CHECK(flags.data()[2] == ApplyOffset::None);
        CHECK(flags.data()[3] == ApplyOffset::None);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("2//-3 4//-5 6//-7", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ 1, -1, -3 });
        CHECK(indices.data()[1] == Index{ 3, -1, -5 });
        CHECK(indices.data()[2] == Index{ 5, -1, -7 });

        CHECK(flags.data()[0] == ApplyOffset::Normal);
        CHECK(flags.data()[1] == ApplyOffset::Normal);
        CHECK(flags.data()[2] == ApplyOffset::Normal);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-2//3 -4//5 -6//7", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -2, -1, 2 });
        CHECK(indices.data()[1] == Index{ -4, -1, 4 });
        CHECK(indices.data()[2] == Index{ -6, -1, 6 });

        CHECK(flags.data()[0] == ApplyOffset::Position);
        CHECK(flags.data()[1] == ApplyOffset::Position);
        CHECK(flags.data()[2] == ApplyOffset::Position);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("-2//-3 -4//-5 -6//-7", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 3);
        CHECK(ec == rapidobj_errc());

        CHECK(indices.data()[0] == Index{ -2, -1, -3 });
        CHECK(indices.data()[1] == Index{ -4, -1, -5 });
        CHECK(indices.data()[2] == Index{ -6, -1, -7 });

        CHECK(flags.data()[0] == (ApplyOffset::Position | ApplyOffset::Normal));
        CHECK(flags.data()[1] == (ApplyOffset::Position | ApplyOffset::Normal));
        CHECK(flags.data()[2] == (ApplyOffset::Position | ApplyOffset::Normal));
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::TooFewIndicesError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace(" ", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::TooFewIndicesError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::TooFewIndicesError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1 2", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::TooFewIndicesError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1 2 3 0", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::IndexOutOfBoundsError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace(
            "1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32 33 34 35 36 37 38 "
            "39 40 41 42 43 44 45 46 47 48 49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64 65 66 67 68 69 70 71 72 73 "
            "74 75 76 77 78 79 80 81 82 83 84 85 86 87 88 89 90 91 92 93 94 95 96 97 98 99 100 101 102 103 104 105 106 "
            "107 108 109 110 111 112 113 114 115 116 117 118 119 120 121 122 123 124 125 126 127 128 129 130 131 132 "
            "133 134 135 136 137 138 139 140 141 142 143 144 145 146 147 148 149 150 151 152 153 154 155 156 157 158 "
            "159 160 161 162 163 164 165 166 167 168 169 170 171 172 173 174 175 176 177 178 179 180 181 182 183 184 "
            "185 186 187 188 189 190 191 192 193 194 195 196 197 198 199 200 201 202 203 204 205 206 207 208 209 210 "
            "211 212 213 214 215 216 217 218 219 220 221 222 223 224 225 226 227 228 229 230 231 232 233 234 235 236 "
            "237 238 239 240 241 242 243 244 245 246 247 248 249 250 251 252 253 254 255 256",
            0,
            0,
            0,
            3,
            255,
            kAllowAll,
            &indices,
            &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::TooManyIndicesError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("/", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace(" / ", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("//", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("/42", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("42/", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("42//", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("42/?/52", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("42///52", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("?", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("? 41", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("41?", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("4?1", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("41 ?", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1 2 3?", 0, 0, 0, 3, 255, kAllowAll, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1 2", 0, 0, 0, 2, 255, kAllowPosition, &indices, &flags);

        CHECK(count == 2);
        CHECK(ec == rapidobj_errc());
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1/1 2/2", 0, 0, 0, 2, 255, kAllowPosition, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1/1/1 2/2/2", 0, 0, 0, 2, 255, kAllowPosition, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1//1 2//2", 0, 0, 0, 2, 255, kAllowPosition, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1 2", 0, 0, 0, 2, 255, kAllowPositionAndTexture, &indices, &flags);

        CHECK(count == 2);
        CHECK(ec == rapidobj_errc());
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1/1 2/2", 0, 0, 0, 2, 255, kAllowPositionAndTexture, &indices, &flags);

        CHECK(count == 2);
        CHECK(ec == rapidobj_errc());
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1/1/1 2/2/2", 0, 0, 0, 2, 255, kAllowPositionAndTexture, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }

    SUBCASE("")
    {
        auto [count, ec] = ParseFace("1//1 2//2", 0, 0, 0, 2, 255, kAllowPositionAndTexture, &indices, &flags);

        CHECK(count == 0);
        CHECK(ec == rapidobj_errc::ParseError);
    }
}

namespace {

struct TrackingAllocState {
    size_t                live_allocs = 0;
    size_t                live_bytes  = 0;
    size_t                total_allocs = 0;
    size_t                fail_after  = static_cast<size_t>(-1);
    std::set<BufferKind>  seen_kinds;
    bool                  all_aligned = true;
};

void* TrackingAlloc(size_t bytes, size_t alignment, BufferKind kind, void* user_data) noexcept
{
    auto* st = static_cast<TrackingAllocState*>(user_data);
    if (st->total_allocs >= st->fail_after) {
        return nullptr;
    }
    if (alignment < 16 || (alignment & (alignment - 1)) != 0) {
        st->all_aligned = false;
    }
    void* p = ::operator new(bytes, std::align_val_t(alignment), std::nothrow);
    if (p == nullptr) {
        return nullptr;
    }
    if ((reinterpret_cast<uintptr_t>(p) % alignment) != 0) {
        st->all_aligned = false;
    }
    ++st->live_allocs;
    ++st->total_allocs;
    st->live_bytes += bytes;
    st->seen_kinds.insert(kind);
    return p;
}

void TrackingDealloc(void* ptr, size_t bytes, size_t alignment, BufferKind, void* user_data) noexcept
{
    auto* st = static_cast<TrackingAllocState*>(user_data);
    --st->live_allocs;
    st->live_bytes -= bytes;
    ::operator delete(ptr, std::align_val_t(alignment));
}

struct BumpArena {
    std::vector<uint8_t> storage;
    size_t               offset       = 0;
    size_t               alloc_count  = 0;
    size_t               mesh_idx_allocs = 0;

    explicit BumpArena(size_t capacity) : storage(capacity + 64) {}

    static void* Alloc(size_t bytes, size_t alignment, BufferKind kind, void* user_data) noexcept
    {
        auto* arena = static_cast<BumpArena*>(user_data);
        uintptr_t base = reinterpret_cast<uintptr_t>(arena->storage.data());
        uintptr_t cur  = base + arena->offset;
        uintptr_t aligned = (cur + alignment - 1) & ~(alignment - 1);
        size_t    next_off = static_cast<size_t>(aligned - base) + bytes;
        if (next_off > arena->storage.size()) {
            return nullptr;
        }
        arena->offset = next_off;
        ++arena->alloc_count;
        if (kind == BufferKind::MeshIndices) {
            ++arena->mesh_idx_allocs;
        }
        return reinterpret_cast<void*>(aligned);
    }
};

class NonSeekableStreamBuf final : public std::streambuf {
  public:
    explicit NonSeekableStreamBuf(std::string_view sv)
    {
        char* p = const_cast<char*>(sv.data());
        setg(p, p, p + sv.size());
    }

  protected:
    pos_type seekoff(off_type, std::ios_base::seekdir, std::ios_base::openmode) override { return pos_type(off_type(-1)); }
    pos_type seekpos(pos_type, std::ios_base::openmode) override { return pos_type(off_type(-1)); }
};

std::string MakeRichSampleObj(bool pad_for_sentinel)
{
    std::string obj =
        "mtllib sample.mtl\n"
        "o mesh_obj\n"
        "v 0.0 0.0 0.0 1.0 0.0 0.0\n"
        "v 1.0 0.0 0.0 0.0 1.0 0.0\n"
        "v 1.0 1.0 0.0 0.0 0.0 1.0\n"
        "v 0.0 1.0 0.0 1.0 1.0 0.0\n"
        "v 0.5 1.5 0.0 1.0 1.0 1.0\n"
        "vt 0.1 0.25\n"
        "vt 0.9 0.75\n"
        "vt 0.5 0.125\n"
        "vt 0.2 0.875\n"
        "vn 0.0 0.0 1.0\n"
        "vn 0.0 1.0 0.0\n"
        "usemtl red\n"
        "s 1\n"
        "f 1/1/1 2/2/1 3/3/1\n"
        "f 1/1/1 3/3/1 4/4/1\n"
        "f 1/1/1 2/2/1 3/3/2 4/4/2\n"
        "s off\n"
        "f 1/1/1 2/2/1 3/3/1 5/2/1 4/4/1\n"
        "l 1/1 2/2 3/3\n"
        "p 1 2 3\n"
        "o lines_only\n"
        "l 1/1 4/4\n"
        "o points_only\n"
        "p 2 4\n"
        "o tri_only\n"
        "f 1/1/1 2/2/1 3/3/1\n"
        "f 2/2/1 3/3/1 4/4/1\n";
    if (pad_for_sentinel) {
        // Add enough trailing triangles so sentinel fast paths (TryParseTriangleFastSentinel) are exercised.
        for (int i = 0; i < 16; ++i) {
            obj += "f 1/1/1 2/2/1 3/3/1\n";
        }
        obj += "# trailing padding comment line to ensure sentinel slack past last face for fast-path tests\n";
        obj += "# second padding comment line exceeding 128 bytes safely\n";
    }
    return obj;
}

bool IndexArraysEqual(const Array<Index>& a, const Array<Index>& b) noexcept
{
    if (a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i) {
        if (!(a[i] == b[i])) {
            return false;
        }
    }
    return true;
}

constexpr std::string_view kSampleMtl =
    "newmtl red\n"
    "Kd 1.0 0.0 0.0\n";

} // namespace

TEST_CASE("rapidobj::ParseBuffer")
{
    SUBCASE("empty buffer")
    {
        auto res = rapidobj::ParseBuffer("");
        CHECK(!res.error);
        CHECK(res.attributes.positions.empty());
        CHECK(res.shapes.empty());
    }

    SUBCASE("parity with ParseStream")
    {
        const std::string obj     = MakeRichSampleObj(true);
        auto              buf_res = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl));
        std::istringstream iss(obj);
        auto              stm_res = rapidobj::ParseStream(iss, MaterialLibrary::String(kSampleMtl));

        REQUIRE(!buf_res.error);
        REQUIRE(!stm_res.error);
        CHECK(buf_res.attributes.positions == stm_res.attributes.positions);
        CHECK(buf_res.attributes.texcoords == stm_res.attributes.texcoords);
        CHECK(buf_res.attributes.normals == stm_res.attributes.normals);
        CHECK(buf_res.attributes.colors == stm_res.attributes.colors);
        REQUIRE(buf_res.shapes.size() == stm_res.shapes.size());
        for (size_t i = 0; i < buf_res.shapes.size(); ++i) {
            CHECK(buf_res.shapes[i].name == stm_res.shapes[i].name);
            CHECK(IndexArraysEqual(buf_res.shapes[i].mesh.indices, stm_res.shapes[i].mesh.indices));
            CHECK(buf_res.shapes[i].mesh.num_face_vertices == stm_res.shapes[i].mesh.num_face_vertices);
            CHECK(buf_res.shapes[i].mesh.material_ids == stm_res.shapes[i].mesh.material_ids);
            CHECK(buf_res.shapes[i].mesh.smoothing_group_ids == stm_res.shapes[i].mesh.smoothing_group_ids);
            CHECK(IndexArraysEqual(buf_res.shapes[i].lines.indices, stm_res.shapes[i].lines.indices));
            CHECK(buf_res.shapes[i].lines.num_line_vertices == stm_res.shapes[i].lines.num_line_vertices);
            CHECK(IndexArraysEqual(buf_res.shapes[i].points.indices, stm_res.shapes[i].points.indices));
        }
        CHECK(buf_res.materials.size() == 1);
    }

    SUBCASE("syntax error diagnostics")
    {
        const std::string bad_syntax = "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 abc\n";
        auto              res_syn    = rapidobj::ParseBuffer(bad_syntax);
        CHECK(res_syn.error);
        CHECK(res_syn.error.line_num == 4);

        const std::string bad_idx = "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 99\n";
        auto              res_idx = rapidobj::ParseBuffer(bad_idx);
        CHECK(res_idx.error);
    }

    SUBCASE("material policy validation")
    {
        auto r1 = rapidobj::ParseBuffer("v 0 0 0\n", MaterialLibrary::Default(Load::Mandatory));
        CHECK(r1.error.code == rapidobj_errc::InvalidArgumentsError);

        auto r2 = rapidobj::ParseBuffer("v 0 0 0\n", MaterialLibrary::SearchPath("relative/dir"));
        CHECK(r2.error.code == rapidobj_errc::MaterialRelativePathError);
    }
}

TEST_CASE("rapidobj::ParseOptions")
{
    const std::string obj = MakeRichSampleObj(true);

    SUBCASE("skip_texcoords and skip_normals across face formats")
    {
        // v/vt/vn with skip_texcoords
        {
            ParseOptions opts{};
            opts.skip_texcoords = true;
            auto res            = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), opts);
            REQUIRE(!res.error);
            CHECK(res.attributes.texcoords.empty());
            CHECK(!res.attributes.normals.empty());
            for (const auto& s : res.shapes) {
                for (const auto& idx : s.mesh.indices) {
                    CHECK(idx.texcoord_index == -1);
                    CHECK(idx.normal_index >= 0);
                }
                for (const auto& idx : s.lines.indices) {
                    CHECK(idx.texcoord_index == -1);
                }
            }
        }

        // v/vt/vn with skip_normals
        {
            ParseOptions opts{};
            opts.skip_normals = true;
            auto res          = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), opts);
            REQUIRE(!res.error);
            CHECK(res.attributes.normals.empty());
            CHECK(!res.attributes.texcoords.empty());
            for (const auto& s : res.shapes) {
                for (const auto& idx : s.mesh.indices) {
                    CHECK(idx.normal_index == -1);
                    CHECK(idx.texcoord_index >= 0);
                }
            }
        }

        // v/vt format + negative indices with skip_texcoords
        {
            std::string vt_obj = "v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\n";
            for (int i = 0; i < 16; ++i) {
                vt_obj += "f 1/1 2/2 3/3\n";
            }
            vt_obj += "f -3/-3 -2/-2 -1/-1\n";
            vt_obj += "# padding for sentinel window over 128 bytes ----------------------------------------------------\n";
            vt_obj += "# second padding line -------------------------------------------------------------------------\n";
            ParseOptions opts{};
            opts.skip_texcoords = true;
            auto res            = rapidobj::ParseBuffer(vt_obj, MaterialLibrary::Ignore(), opts);
            REQUIRE(!res.error);
            CHECK(res.attributes.texcoords.empty());
            REQUIRE(res.shapes.size() == 1);
            CHECK(res.shapes[0].mesh.num_face_vertices.size() == 17);
            for (const auto& idx : res.shapes[0].mesh.indices) {
                CHECK(idx.position_index >= 0);
                CHECK(idx.texcoord_index == -1);
                CHECK(idx.normal_index == -1);
            }
        }

        // v//vn format with skip_normals
        {
            std::string vn_obj = "v 0 0 0\nv 1 0 0\nv 0 1 0\nvn 0 0 1\n";
            for (int i = 0; i < 16; ++i) {
                vn_obj += "f 1//1 2//1 3//1\n";
            }
            vn_obj += "# padding for sentinel window over 128 bytes ----------------------------------------------------\n";
            vn_obj += "# second padding line -------------------------------------------------------------------------\n";
            ParseOptions opts{};
            opts.skip_normals = true;
            auto res          = rapidobj::ParseBuffer(vn_obj, MaterialLibrary::Ignore(), opts);
            REQUIRE(!res.error);
            CHECK(res.attributes.normals.empty());
            REQUIRE(res.shapes.size() == 1);
            CHECK(res.shapes[0].mesh.num_face_vertices.size() == 16);
            for (const auto& idx : res.shapes[0].mesh.indices) {
                CHECK(idx.normal_index == -1);
            }
        }
    }

    SUBCASE("skip_colors, skip_smoothing, skip_materials, skip_lines, skip_points")
    {
        auto ref = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl));
        REQUIRE(!ref.error);
        CHECK(!ref.attributes.colors.empty());
        CHECK(ref.shapes.size() == 4);

        ParseOptions opts{};
        opts.skip_colors    = true;
        opts.skip_smoothing = true;
        opts.skip_materials = true;
        opts.skip_lines     = true;
        opts.skip_points    = true;

        // Even with Default() and missing sample.mtl, skip_materials succeeds cleanly.
        auto res = rapidobj::ParseBuffer(obj, MaterialLibrary::Default(), opts);
        REQUIRE(!res.error);
        CHECK(res.attributes.positions == ref.attributes.positions);
        CHECK(res.attributes.colors.empty());
        CHECK(res.materials.empty());
        // lines_only and points_only shapes are omitted when lines/points are skipped.
        REQUIRE(res.shapes.size() == 2);
        CHECK(res.shapes[0].name == "mesh_obj");
        CHECK(res.shapes[1].name == "tri_only");
        for (const auto& s : res.shapes) {
            CHECK(s.mesh.material_ids.empty());
            CHECK(s.mesh.smoothing_group_ids.empty());
            CHECK(s.lines.indices.empty());
            CHECK(s.lines.num_line_vertices.empty());
            CHECK(s.points.indices.empty());
        }
    }

    SUBCASE("flip_texcoord_v")
    {
        auto ref = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl));
        REQUIRE(!ref.error);

        ParseOptions opts{};
        opts.flip_texcoord_v = true;
        auto res             = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), opts);
        REQUIRE(!res.error);
        REQUIRE(res.attributes.texcoords.size() == ref.attributes.texcoords.size());
        for (size_t i = 0; i < ref.attributes.texcoords.size(); i += 2) {
            CHECK(res.attributes.texcoords[i] == ref.attributes.texcoords[i]);
            CHECK(res.attributes.texcoords[i + 1] == 1.0f - ref.attributes.texcoords[i + 1]);
        }
    }

    SUBCASE("triangulate matches ParseBuffer + Triangulate bit-for-bit")
    {
        auto ref = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl));
        REQUIRE(!ref.error);
        REQUIRE(rapidobj::Triangulate(ref));

        ParseOptions opts{};
        opts.triangulate = true;
        auto res         = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), opts);
        REQUIRE(!res.error);
        REQUIRE(res.shapes.size() == ref.shapes.size());
        for (size_t i = 0; i < ref.shapes.size(); ++i) {
            CHECK(IndexArraysEqual(res.shapes[i].mesh.indices, ref.shapes[i].mesh.indices));
            CHECK(res.shapes[i].mesh.num_face_vertices == ref.shapes[i].mesh.num_face_vertices);
            CHECK(res.shapes[i].mesh.material_ids == ref.shapes[i].mesh.material_ids);
            CHECK(res.shapes[i].mesh.smoothing_group_ids == ref.shapes[i].mesh.smoothing_group_ids);
        }
    }

    SUBCASE("max_threads = 1 matches default multi-threaded parse")
    {
        // Build a >1.2 MiB OBJ to force multi-threaded chunking on the default path.
        std::string big;
        big.reserve(1400000);
        big += "v 0.0 0.0 0.0\nv 1.0 0.0 0.0\nv 1.0 1.0 0.0\nv 0.0 1.0 0.0\n";
        big += "vt 0.0 0.0\nvt 1.0 0.0\nvt 1.0 1.0\nvt 0.0 1.0\n";
        for (int i = 0; i < 65000; ++i) {
            big += "f 1/1 2/2 3/3\n";
        }
        auto ref = rapidobj::ParseBuffer(big, MaterialLibrary::Ignore());
        REQUIRE(!ref.error);

        ParseOptions opts{};
        opts.max_threads = 1;
        auto res         = rapidobj::ParseBuffer(big, MaterialLibrary::Ignore(), opts);
        REQUIRE(!res.error);
        CHECK(res.attributes.positions == ref.attributes.positions);
        CHECK(res.attributes.texcoords == ref.attributes.texcoords);
        REQUIRE(res.shapes.size() == 1);
        CHECK(IndexArraysEqual(res.shapes[0].mesh.indices, ref.shapes[0].mesh.indices));
    }

    SUBCASE("non-seekable ParseStream applies all ParseOptions via legacy path")
    {
        NonSeekableStreamBuf sbuf(obj);
        std::istream         non_seek(&sbuf);

        TrackingAllocState alloc_state{};
        ParseOptions       opts{};
        opts.skip_texcoords       = false;
        opts.flip_texcoord_v      = true;
        opts.skip_normals         = true;
        opts.skip_colors          = true;
        opts.skip_smoothing       = true;
        opts.skip_materials       = true;
        opts.skip_lines           = true;
        opts.skip_points          = true;
        opts.triangulate          = true;
        opts.allocator.allocate   = TrackingAlloc;
        opts.allocator.deallocate = TrackingDealloc;
        opts.allocator.user_data  = &alloc_state;

        {
            auto res = rapidobj::ParseStream(non_seek, MaterialLibrary::Default(), opts);
            REQUIRE(!res.error);
            CHECK(res.attributes.positions.is_custom_allocated());
            CHECK(res.attributes.texcoords.is_custom_allocated());
            CHECK(res.attributes.texcoords[1] == 1.0f - 0.25f);
            CHECK(res.attributes.normals.empty());
            CHECK(res.attributes.colors.empty());
            CHECK(res.materials.empty());
            REQUIRE(res.shapes.size() == 2);
            for (const auto& s : res.shapes) {
                CHECK(s.mesh.indices.is_custom_allocated());
                CHECK(s.mesh.num_face_vertices.is_custom_allocated());
                CHECK(s.mesh.material_ids.empty());
                CHECK(s.mesh.smoothing_group_ids.empty());
                CHECK(s.lines.indices.empty());
                CHECK(s.points.indices.empty());
                for (auto nfv : s.mesh.num_face_vertices) {
                    CHECK(nfv == 3);
                }
                for (const auto& idx : s.mesh.indices) {
                    CHECK(idx.normal_index == -1);
                }
            }
            CHECK(alloc_state.all_aligned);
            CHECK(alloc_state.live_allocs > 0);
        }
        CHECK(alloc_state.live_allocs == 0);
        CHECK(alloc_state.live_bytes == 0);
    }
}

TEST_CASE("rapidobj::BufferAllocator")
{
    const std::string obj = MakeRichSampleObj(true);

    SUBCASE("tracking allocator covers every BufferKind with 16B alignment and zero leaks")
    {
        TrackingAllocState state{};
        ParseOptions       opts{};
        opts.allocator.allocate   = TrackingAlloc;
        opts.allocator.deallocate = TrackingDealloc;
        opts.allocator.user_data  = &state;

        {
            auto res = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), opts);
            REQUIRE(!res.error);
            CHECK(state.all_aligned);
            CHECK(state.live_allocs > 0);
            CHECK(res.attributes.positions.is_custom_allocated());
            CHECK(res.attributes.texcoords.is_custom_allocated());
            CHECK(res.attributes.normals.is_custom_allocated());
            CHECK(res.attributes.colors.is_custom_allocated());
            CHECK(state.seen_kinds.count(BufferKind::Positions) == 1);
            CHECK(state.seen_kinds.count(BufferKind::Texcoords) == 1);
            CHECK(state.seen_kinds.count(BufferKind::Normals) == 1);
            CHECK(state.seen_kinds.count(BufferKind::Colors) == 1);
            CHECK(state.seen_kinds.count(BufferKind::MeshIndices) == 1);
            CHECK(state.seen_kinds.count(BufferKind::MeshFaceVertices) == 1);
            CHECK(state.seen_kinds.count(BufferKind::MeshMaterialIds) == 1);
            CHECK(state.seen_kinds.count(BufferKind::MeshSmoothingGroupIds) == 1);
            CHECK(state.seen_kinds.count(BufferKind::LineIndices) == 1);
            CHECK(state.seen_kinds.count(BufferKind::LineVertices) == 1);
            CHECK(state.seen_kinds.count(BufferKind::PointIndices) == 1);

            // Verify move semantics do not double-free custom Array<T>
            Array<float> moved = std::move(res.attributes.positions);
            CHECK(moved.is_custom_allocated());
            CHECK(res.attributes.positions.empty());
            CHECK(!res.attributes.positions.is_custom_allocated());
        }
        CHECK(state.live_allocs == 0);
        CHECK(state.live_bytes == 0);
    }

    SUBCASE("bump arena (deallocate == nullptr) with triangulate avoids wasting arena on pre-triangulated quads")
    {
        BumpArena    arena(64 * 1024);
        ParseOptions opts{};
        opts.triangulate          = true;
        opts.skip_lines           = true;
        opts.skip_points          = true;
        opts.allocator.allocate   = BumpArena::Alloc;
        opts.allocator.deallocate = nullptr;
        opts.allocator.user_data  = &arena;

        auto res = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), opts);
        REQUIRE(!res.error);
        REQUIRE(res.shapes.size() == 2);
        // Exactly 2 MeshIndices allocations total (one for tri_only in Pass 2, one for mesh_obj in Triangulate),
        // proving the temporary un-triangulated quad mesh did NOT consume arena space.
        CHECK(arena.mesh_idx_allocs == 2);
        for (const auto& s : res.shapes) {
            CHECK(s.mesh.indices.is_custom_allocated());
            for (auto nfv : s.mesh.num_face_vertices) {
                CHECK(nfv == 3);
            }
        }
    }

    SUBCASE("OOM in custom allocator returns not_enough_memory and leaks nothing")
    {
        // Fail during initial Pass 2 allocation
        for (size_t fail_at : { size_t(0), size_t(1), size_t(4) }) {
            TrackingAllocState state{};
            state.fail_after          = fail_at;
            ParseOptions opts{};
            opts.allocator.allocate   = TrackingAlloc;
            opts.allocator.deallocate = TrackingDealloc;
            opts.allocator.user_data  = &state;

            auto res = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), opts);
            CHECK(res.error.code == std::make_error_code(std::errc::not_enough_memory));
            CHECK(res.attributes.positions.empty());
            CHECK(res.shapes.empty());
            CHECK(state.live_allocs == 0);
            CHECK(state.live_bytes == 0);
        }

        // Fail during Triangulate allocation
        {
            TrackingAllocState probe{};
            ParseOptions       probe_opts{};
            probe_opts.triangulate          = true;
            probe_opts.allocator.allocate   = TrackingAlloc;
            probe_opts.allocator.deallocate = TrackingDealloc;
            probe_opts.allocator.user_data  = &probe;
            {
                auto ok_res = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), probe_opts);
                REQUIRE(!ok_res.error);
            }
            REQUIRE(probe.total_allocs > 1);

            TrackingAllocState state{};
            state.fail_after          = probe.total_allocs - 1;
            ParseOptions opts{};
            opts.triangulate          = true;
            opts.allocator.allocate   = TrackingAlloc;
            opts.allocator.deallocate = TrackingDealloc;
            opts.allocator.user_data  = &state;

            auto res = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl), opts);
            CHECK(res.error.code == std::make_error_code(std::errc::not_enough_memory));
            CHECK(res.attributes.positions.empty());
            CHECK(res.shapes.empty());
            CHECK(state.live_allocs == 0);
            CHECK(state.live_bytes == 0);
        }
    }
}

namespace {

void DecodeOctahedralS16(int16_t ox_i, int16_t oy_i, float out[3]) noexcept
{
    const float ox = static_cast<float>(ox_i) / 32767.0f;
    const float oy = static_cast<float>(oy_i) / 32767.0f;
    float       nx = ox;
    float       ny = oy;
    float       nz = 1.0f - std::fabs(ox) - std::fabs(oy);
    if (nz < 0.0f) {
        const float fx = (1.0f - std::fabs(ny)) * (nx >= 0.0f ? 1.0f : -1.0f);
        const float fy = (1.0f - std::fabs(nx)) * (ny >= 0.0f ? 1.0f : -1.0f);
        nx             = fx;
        ny             = fy;
    }
    const float inv = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
    out[0]          = nx * inv;
    out[1]          = ny * inv;
    out[2]          = nz * inv;
}

template <typename T>
bool PodArraysEqual(const Array<T>& a, const Array<T>& b) noexcept
{
    if (a.size() != b.size()) {
        return false;
    }
    if (a.empty()) {
        return true;
    }
    return std::memcmp(a.data(), b.data(), a.size() * sizeof(T)) == 0;
}

} // namespace

TEST_CASE("rapidobj::BuildGpuMesh")
{
    SUBCASE("vertex unification, seam splitting, auto-triangulation, and material submeshes")
    {
        const std::string mtl =
            "newmtl matA\nKd 1 0 0\n"
            "newmtl matB\nKd 0 1 0\n";
        // Position 1 is referenced with two different UVs/normals (seam split), while shared corners merge.
        const std::string obj =
            "mtllib test.mtl\n"
            "o shape0\n"
            "v 0 0 0 1 0 0\n"
            "v 1 0 0 0 1 0\n"
            "v 1 1 0 0 0 1\n"
            "v 0 1 0 1 1 0\n"
            "vt 0.0 0.0\n"
            "vt 1.0 0.0\n"
            "vt 1.0 1.0\n"
            "vt 0.0 1.0\n"
            "vt 0.5 0.5\n"
            "vn 0 0 1\n"
            "vn 0 1 0\n"
            "usemtl matA\n"
            "f 1/1/1 2/2/1 3/3/1 4/4/1\n" // quad -> 2 triangles (matA)
            "usemtl matB\n"
            "f 1/5/2 2/2/1 3/3/1\n" // seam on pos 1 (matB)
            "usemtl matA\n"
            "f 1/1/1 3/3/1 4/4/1\n" // interleaved matA -> bucketed with first matA!
            "o shape1\n"
            "usemtl matB\n"
            "f 2/2/1 3/3/1 4/4/1\n";

        auto parsed = rapidobj::ParseBuffer(obj, MaterialLibrary::String(mtl));
        REQUIRE(!parsed.error);

        GpuMeshOptions opts{};
        opts.split_by_material     = true;
        opts.merge_shapes          = false;
        opts.prefer_uint16_indices = true;
        auto gpu                   = rapidobj::BuildGpuMesh(parsed, opts);
        REQUIRE(!gpu.error);

        // 4 base corners + 1 seam split at pos 1 (1/5/2) = 5 unique vertices
        CHECK(gpu.vertex_count == 5);
        CHECK(gpu.index_count == 15); // 5 triangles total
        CHECK(gpu.indices16.size() == 15);
        CHECK(gpu.indices32.empty());
        CHECK(gpu.positions.size() == 15);
        CHECK(gpu.normals_f32.size() == 15);
        CHECK(gpu.texcoords_f32.size() == 10);
        CHECK(gpu.colors_f32.size() == 15);

        // Submeshes: (shape0, matA)=3 tris (9 idx), (shape0, matB)=1 tri (3 idx), (shape1, matB)=1 tri (3 idx)
        REQUIRE(gpu.submeshes.size() == 3);
        CHECK(gpu.submeshes[0].shape_index == 0);
        CHECK(gpu.submeshes[0].material_id == 0);
        CHECK(gpu.submeshes[0].first_index == 0);
        CHECK(gpu.submeshes[0].index_count == 9);
        CHECK(gpu.submeshes[1].shape_index == 0);
        CHECK(gpu.submeshes[1].material_id == 1);
        CHECK(gpu.submeshes[1].first_index == 9);
        CHECK(gpu.submeshes[1].index_count == 3);
        CHECK(gpu.submeshes[2].shape_index == 1);
        CHECK(gpu.submeshes[2].material_id == 1);
        CHECK(gpu.submeshes[2].first_index == 12);
        CHECK(gpu.submeshes[2].index_count == 3);

        // Bounds check: unit square in XY
        CHECK(gpu.bounds.aabb_min[0] == doctest::Approx(0.0f));
        CHECK(gpu.bounds.aabb_min[1] == doctest::Approx(0.0f));
        CHECK(gpu.bounds.aabb_max[0] == doctest::Approx(1.0f));
        CHECK(gpu.bounds.aabb_max[1] == doctest::Approx(1.0f));
        CHECK(gpu.bounds.sphere_radius == doctest::Approx(std::sqrt(0.5f)).epsilon(1e-4));

        // merge_shapes = true merges (shape0, matB) and (shape1, matB) -> 2 submeshes total
        opts.merge_shapes = true;
        auto merged       = rapidobj::BuildGpuMesh(parsed, opts);
        REQUIRE(!merged.error);
        REQUIRE(merged.submeshes.size() == 2);
        CHECK(merged.submeshes[0].shape_index == 0xFFFFFFFFu);
        CHECK(merged.submeshes[0].material_id == 0);
        CHECK(merged.submeshes[0].index_count == 9);
        CHECK(merged.submeshes[1].material_id == 1);
        CHECK(merged.submeshes[1].index_count == 6);
    }

    SUBCASE("compact GPU formats (OctahedralS16, Float16x2, Rgba8Unorm, float4 positions) and smooth normal generation")
    {
        // Exact IEEE binary16 checks
        CHECK(detail::Float32ToFloat16Bits(0.0f) == 0x0000u);
        CHECK(detail::Float32ToFloat16Bits(-0.0f) == 0x8000u);
        CHECK(detail::Float32ToFloat16Bits(0.25f) == 0x3400u);
        CHECK(detail::Float32ToFloat16Bits(0.5f) == 0x3800u);
        CHECK(detail::Float32ToFloat16Bits(1.0f) == 0x3C00u);
        CHECK(detail::Float32ToFloat16Bits(-0.5f) == 0xB800u);
        CHECK(detail::Float32ToFloat16Bits(65504.0f) == 0x7BFFu);
        CHECK(detail::Float32ToFloat16Bits(1.0f / 16777216.0f) == 0x0001u); // 2^-24 smallest subnormal

        // Octahedral round-trip across cardinal & diagonal directions
        const float dirs[8][3] = {
            { 1.0f, 0.0f, 0.0f },  { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f },   { 0.0f, -1.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f },  { 0.0f, 0.0f, -1.0f }, { 1.0f, 2.0f, 3.0f },   { -2.0f, -1.0f, -3.0f },
        };
        for (size_t i = 0; i < 8; ++i) {
            int16_t enc[2] = {};
            detail::EncodeOctahedralS16(dirs[i][0], dirs[i][1], dirs[i][2], enc);
            float dec[3] = {};
            DecodeOctahedralS16(enc[0], enc[1], dec);
            const float inv =
                1.0f / std::sqrt(dirs[i][0] * dirs[i][0] + dirs[i][1] * dirs[i][1] + dirs[i][2] * dirs[i][2]);
            const float dot = dec[0] * dirs[i][0] * inv + dec[1] * dirs[i][1] * inv + dec[2] * dirs[i][2] * inv;
            CHECK(dot > 0.9999f);
        }

        // Position-only + UV + vertex color OBJ (no vn -> generate_normals_if_missing)
        const std::string obj =
            "v 0 0 0 1.0 0.0 0.5\n"
            "v 1 0 0 0.0 1.0 0.0\n"
            "v 1 1 0 0.0 0.0 1.0\n"
            "v 0 1 0 1.0 1.0 1.0\n"
            "vt 0.25 0.5\n"
            "vt 1.0 -0.5\n"
            "f 1/1 2/2 3/1 4/2\n";
        auto parsed = rapidobj::ParseBuffer(obj, MaterialLibrary::Ignore());
        REQUIRE(!parsed.error);
        CHECK(parsed.attributes.normals.empty());

        GpuMeshOptions opts{};
        opts.normal_format               = GpuNormalFormat::OctahedralS16;
        opts.texcoord_format             = GpuTexcoordFormat::Float16x2;
        opts.color_format                = GpuColorFormat::Rgba8Unorm;
        opts.pad_positions_to_vec4       = true;
        opts.prefer_uint16_indices       = false;
        opts.generate_normals_if_missing = true;

        auto gpu = rapidobj::BuildGpuMesh(parsed, opts);
        REQUIRE(!gpu.error);
        CHECK(gpu.position_stride_floats == 4);
        CHECK(gpu.positions.size() == gpu.vertex_count * 4u);
        for (uint32_t v = 0; v < gpu.vertex_count; ++v) {
            CHECK(gpu.positions[v * 4u + 3u] == 1.0f);
        }
        CHECK(gpu.normals_f32.empty());
        CHECK(gpu.normals_oct16.size() == gpu.vertex_count * 2u);
        for (uint32_t v = 0; v < gpu.vertex_count; ++v) {
            float n[3] = {};
            DecodeOctahedralS16(gpu.normals_oct16[v * 2u + 0u], gpu.normals_oct16[v * 2u + 1u], n);
            CHECK(n[2] > 0.9999f); // CCW XY quad normal is +Z
        }
        CHECK(gpu.texcoords_f32.empty());
        CHECK(gpu.texcoords_f16.size() == gpu.vertex_count * 2u);
        CHECK(gpu.texcoords_f16[0] == 0x3400u); // 0.25
        CHECK(gpu.texcoords_f16[1] == 0x3800u); // 0.5
        CHECK(gpu.colors_f32.empty());
        CHECK(gpu.colors_rgba8.size() == gpu.vertex_count * 4u);
        CHECK(gpu.colors_rgba8[0] == 255u);
        CHECK(gpu.colors_rgba8[1] == 0u);
        CHECK(gpu.colors_rgba8[2] == 128u);
        CHECK(gpu.colors_rgba8[3] == 255u);
        CHECK(gpu.indices16.empty());
        CHECK(gpu.indices32.size() == 6);
    }

    SUBCASE("meshlets respect limits, preserve all triangles, and compute valid bounds + backface cones")
    {
        // Build a 10x10 planar grid in XY (100 vertices, 162 triangles, all facing +Z)
        std::string obj;
        obj.reserve(8192);
        const int N = 10;
        for (int y = 0; y < N; ++y) {
            for (int x = 0; x < N; ++x) {
                obj += "v " + std::to_string(x) + " " + std::to_string(y) + " 0\n";
            }
        }
        for (int y = 0; y < N - 1; ++y) {
            for (int x = 0; x < N - 1; ++x) {
                const int v0 = y * N + x + 1;
                const int v1 = v0 + 1;
                const int v2 = v0 + N;
                const int v3 = v2 + 1;
                obj += "f " + std::to_string(v0) + " " + std::to_string(v1) + " " + std::to_string(v3) + "\n";
                obj += "f " + std::to_string(v0) + " " + std::to_string(v3) + " " + std::to_string(v2) + "\n";
            }
        }
        auto parsed = rapidobj::ParseBuffer(obj, MaterialLibrary::Ignore());
        REQUIRE(!parsed.error);

        GpuMeshOptions opts{};
        opts.build_meshlets        = true;
        opts.max_meshlet_vertices  = 16;
        opts.max_meshlet_triangles = 18;
        auto gpu                   = rapidobj::BuildGpuMesh(parsed, opts);
        REQUIRE(!gpu.error);
        REQUIRE(gpu.submeshes.size() == 1);
        CHECK(gpu.meshlets.size() >= 9);
        CHECK(gpu.meshlets.size() == gpu.meshlet_bounds.size());
        CHECK(gpu.submeshes[0].first_meshlet == 0);
        CHECK(gpu.submeshes[0].meshlet_count == gpu.meshlets.size());

        uint32_t total_ml_tris = 0;
        for (size_t mi = 0; mi < gpu.meshlets.size(); ++mi) {
            const GpuMeshlet&       ml = gpu.meshlets[mi];
            const GpuMeshletBounds& mb = gpu.meshlet_bounds[mi];
            CHECK(ml.vertex_count >= 3);
            CHECK(ml.vertex_count <= 16);
            CHECK(ml.triangle_count >= 1);
            CHECK(ml.triangle_count <= 18);
            total_ml_tris += ml.triangle_count;

            // Every vertex in meshlet must lie inside its bounding sphere
            for (uint32_t lv = 0; lv < ml.vertex_count; ++lv) {
                const uint32_t gv = gpu.meshlet_vertices[ml.vertex_offset + lv];
                CHECK(gv < gpu.vertex_count);
                const float* p  = gpu.positions.data() + static_cast<size_t>(gv) * 3;
                const float  dx = p[0] - mb.center[0];
                const float  dy = p[1] - mb.center[1];
                const float  dz = p[2] - mb.center[2];
                CHECK(std::sqrt(dx * dx + dy * dy + dz * dz) <= mb.radius + 1e-4f);
            }
            // Every local triangle index must be < ml.vertex_count
            for (uint32_t t = 0; t < ml.triangle_count * 3u; ++t) {
                CHECK(gpu.meshlet_triangles[ml.triangle_offset + t] < ml.vertex_count);
            }
            // Planar +Z mesh -> tight +Z backface cone
            CHECK(mb.cone_axis_s8[0] == 0);
            CHECK(mb.cone_axis_s8[1] == 0);
            CHECK(mb.cone_axis_s8[2] == 127);
            CHECK(mb.cone_cutoff < 0.01f);
            CHECK(mb.cone_cutoff_s8 <= 1);
        }
        CHECK(total_ml_tris * 3u == gpu.index_count);
    }

    SUBCASE("large 64-bucket parallel path (>65536 positions) is bit-exact across max_threads=1 vs 4")
    {
        // Build a synthetic Result directly with 70,000 positions (>65536 triggers parallel 64-bucket path)
        const uint32_t P = 70000;
        const uint32_t T = 70000;
        Result         synth{};
        synth.attributes.positions = Array<float>(static_cast<size_t>(P) * 3);
        synth.attributes.texcoords = Array<float>(static_cast<size_t>(P) * 2);
        synth.attributes.normals   = Array<float>(static_cast<size_t>(P) * 3);
        for (uint32_t i = 0; i < P; ++i) {
            synth.attributes.positions[i * 3u + 0u] = static_cast<float>(i & 255u);
            synth.attributes.positions[i * 3u + 1u] = static_cast<float>((i >> 8) & 255u);
            synth.attributes.positions[i * 3u + 2u] = static_cast<float>(i) * 0.001f;
            synth.attributes.texcoords[i * 2u + 0u] = static_cast<float>(i & 63u) / 64.0f;
            synth.attributes.texcoords[i * 2u + 1u] = static_cast<float>((i >> 6) & 63u) / 64.0f;
            synth.attributes.normals[i * 3u + 0u]   = 0.0f;
            synth.attributes.normals[i * 3u + 1u]   = 0.0f;
            synth.attributes.normals[i * 3u + 2u]   = 1.0f;
        }
        Shape sh{};
        sh.name                   = "big";
        sh.mesh.indices           = Array<Index>(static_cast<size_t>(T) * 3);
        sh.mesh.num_face_vertices = Array<uint8_t>(T);
        for (uint32_t t = 0; t < T; ++t) {
            const int v0 = static_cast<int>(t);
            const int v1 = static_cast<int>((t + 1u) % P);
            const int v2 = static_cast<int>((t + 257u) % P);
            // Alternate UV on every 10th triangle to exercise seam overflow chains across buckets
            const int uv0                  = (t % 10u == 0u) ? ((v0 + 1) % static_cast<int>(P)) : v0;
            sh.mesh.indices[t * 3u + 0u]   = Index{ v0, uv0, v0 };
            sh.mesh.indices[t * 3u + 1u]   = Index{ v1, v1, v1 };
            sh.mesh.indices[t * 3u + 2u]   = Index{ v2, v2, v2 };
            sh.mesh.num_face_vertices[t]   = 3u;
        }
        synth.shapes.push_back(std::move(sh));

        GpuMeshOptions opts1{};
        opts1.normal_format   = GpuNormalFormat::OctahedralS16;
        opts1.texcoord_format = GpuTexcoordFormat::Float16x2;
        opts1.build_meshlets  = true;
        opts1.max_threads     = 1;

        GpuMeshOptions opts4 = opts1;
        opts4.max_threads    = 4;

        auto g1 = rapidobj::BuildGpuMesh(synth, opts1);
        auto g4 = rapidobj::BuildGpuMesh(synth, opts4);
        REQUIRE(!g1.error);
        REQUIRE(!g4.error);
        CHECK(g1.vertex_count > P); // seam splits created extra vertices
        CHECK(g1.vertex_count == g4.vertex_count);
        CHECK(g1.index_count == g4.index_count);
        CHECK(g1.indices16.empty());
        CHECK(g1.indices32.size() == static_cast<size_t>(T) * 3);
        CHECK(PodArraysEqual(g1.positions, g4.positions));
        CHECK(PodArraysEqual(g1.normals_oct16, g4.normals_oct16));
        CHECK(PodArraysEqual(g1.texcoords_f16, g4.texcoords_f16));
        CHECK(PodArraysEqual(g1.indices32, g4.indices32));
        CHECK(PodArraysEqual(g1.meshlets, g4.meshlets));
        CHECK(PodArraysEqual(g1.meshlet_vertices, g4.meshlet_vertices));
        CHECK(PodArraysEqual(g1.meshlet_triangles, g4.meshlet_triangles));
        CHECK(PodArraysEqual(g1.meshlet_bounds, g4.meshlet_bounds));
        CHECK(std::memcmp(&g1.bounds, &g4.bounds, sizeof(GpuBounds)) == 0);
    }

    SUBCASE("custom BufferAllocator covers all Gpu* BufferKinds with 16B alignment, zero leaks, and clean OOM")
    {
        const std::string obj = MakeRichSampleObj(false);
        auto              parsed = rapidobj::ParseBuffer(obj, MaterialLibrary::String(kSampleMtl));
        REQUIRE(!parsed.error);

        TrackingAllocState state{};
        GpuMeshOptions     opts{};
        opts.normal_format        = GpuNormalFormat::OctahedralS16;
        opts.texcoord_format      = GpuTexcoordFormat::Float16x2;
        opts.color_format         = GpuColorFormat::Rgba8Unorm;
        opts.build_meshlets       = true;
        opts.allocator.allocate   = TrackingAlloc;
        opts.allocator.deallocate = TrackingDealloc;
        opts.allocator.user_data  = &state;

        {
            auto gpu = rapidobj::BuildGpuMesh(parsed, opts);
            REQUIRE(!gpu.error);
            CHECK(state.all_aligned);
            CHECK(gpu.positions.is_custom_allocated());
            CHECK(gpu.normals_oct16.is_custom_allocated());
            CHECK(gpu.texcoords_f16.is_custom_allocated());
            CHECK(gpu.colors_rgba8.is_custom_allocated());
            CHECK(gpu.indices16.is_custom_allocated());
            CHECK(gpu.meshlets.is_custom_allocated());
            CHECK(gpu.meshlet_vertices.is_custom_allocated());
            CHECK(gpu.meshlet_triangles.is_custom_allocated());
            CHECK(gpu.meshlet_bounds.is_custom_allocated());
            CHECK(state.seen_kinds.count(BufferKind::GpuPositions) == 1);
            CHECK(state.seen_kinds.count(BufferKind::GpuNormals) == 1);
            CHECK(state.seen_kinds.count(BufferKind::GpuTexcoords) == 1);
            CHECK(state.seen_kinds.count(BufferKind::GpuColors) == 1);
            CHECK(state.seen_kinds.count(BufferKind::GpuIndices) == 1);
            CHECK(state.seen_kinds.count(BufferKind::GpuMeshlets) == 1);
            CHECK(state.seen_kinds.count(BufferKind::GpuMeshletVertices) == 1);
            CHECK(state.seen_kinds.count(BufferKind::GpuMeshletTriangles) == 1);
            CHECK(state.seen_kinds.count(BufferKind::GpuMeshletBounds) == 1);
        }
        CHECK(state.live_allocs == 0);
        CHECK(state.live_bytes == 0);

        // OOM sweep across allocation indices -> clean not_enough_memory and zero leaks
        for (size_t fail_at : { size_t(0), size_t(2), size_t(6), size_t(8) }) {
            TrackingAllocState oom_state{};
            oom_state.fail_after      = fail_at;
            opts.allocator.user_data  = &oom_state;
            auto gpu                  = rapidobj::BuildGpuMesh(parsed, opts);
            CHECK(gpu.error.code == std::make_error_code(std::errc::not_enough_memory));
            CHECK(gpu.positions.empty());
            CHECK(gpu.meshlets.empty());
            CHECK(oom_state.live_allocs == 0);
            CHECK(oom_state.live_bytes == 0);
        }
    }
}
