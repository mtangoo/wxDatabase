#ifndef WX_DATABASE_DECIMAL_CODEC_H
#define WX_DATABASE_DECIMAL_CODEC_H

#include <bignum/decimal.hpp>
#include <string>

namespace wxDatabaseDecimal
{
    // Bound expansion of exponents before passing untrusted input to bignum's atoi.
    constexpr int maxScale = 131072;

    inline bool Parse(const std::string& text, bignum::decimal& result)
    {
        if (text.empty() || text.size() > 2 * maxScale) return false;
        size_t i = (text[0] == '-' || text[0] == '+') ? 1 : 0;
        const auto digit = [&]() { return i < text.size() && text[i] >= '0' && text[i] <= '9'; };
        const size_t start = i;
        while (digit()) ++i;
        const bool integer = i != start;
        int scale = 0;
        if (i < text.size() && text[i] == '.')
        {
            ++i;
            while (digit())
            {
                ++i;
                ++scale;
            }
        }
        if (!integer && !scale) return false;
        if (i < text.size() && (text[i] == 'e' || text[i] == 'E'))
        {
            ++i;
            const bool negative = i < text.size() && text[i] == '-';
            if (negative || (i < text.size() && text[i] == '+')) ++i;
            if (!digit()) return false;
            int exponent = 0;
            while (digit())
            {
                exponent = exponent * 10 + (text[i++] - '0');
                if (exponent > maxScale) return false;
            }
            scale += negative ? exponent : -exponent;
        }
        if (i != text.size() || scale > maxScale) return false;

        result = bignum::decimal(text);
        // The constructor normalizes trailing zeros. Retain the SQL scale separately.
        result.set_user_scale(scale);
        return result.size() <= bignum::decimal::max_digs && result.current_scale() >= -maxScale;
    }

    inline std::string Format(bignum::decimal value)
    {
        const int scale = value.isfloat() ? value.current_scale() : value.scale();
        if (value.size() > bignum::decimal::max_digs || scale > maxScale || scale < -maxScale ||
            value.current_scale() > maxScale || value.current_scale() < -maxScale)
            return {};
        // Refuse implicit rounding. The caller can explicitly round arithmetic results.
        value.trim_all_zeros();
        const int current = value.current_scale();
        if (!value.iszero() && current > scale) return {};

        // Format the coefficient separately to avoid scientific notation and locale conversions.
        value.change_scale_to(0);
        value.set_user_scale(0);
        std::string digits = value.to_string();
        const size_t sign = value.isneg() ? 1 : 0;
        if (current < 0) digits.append(-current, '0');
        if (current > 0)
        {
            const size_t required = sign + current + 1;
            if (digits.size() < required) digits.insert(sign, required - digits.size(), '0');
            digits.insert(digits.size() - current, 1, '.');
        }
        if (scale > 0 && current <= 0) digits += '.';
        if (scale > 0) digits.append(scale - (current > 0 ? current : 0), '0');
        return digits;
    }
}
#endif
