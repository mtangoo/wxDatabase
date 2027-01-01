//
// rational.cpp
//
// Bill Seymour, 2026-04-09
//
// Copyright Bill Seymour 2026.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// This file contains definitions of non-inline functions
// for the rational number library in rational.hpp.
//

#include "rational.hpp"

#include <stdexcept>
#include <cfloat>
#include <cmath>

namespace {

using std::move;
using std::string;

//
// Raise an unsigned to an integral power.
// Used in init_string() and rational(const decimal&).
// Requires exp > 0 which is statically proveable.
//
unsigned raise(unsigned val, int exp)
{
    unsigned part = 1U;

    while (exp > 1)
    {
        if ((exp & 1) != 0)
        {
            part *= val;
        }
        val *= val;
        exp >>= 1;
    }
    return part * val;
}

//
// RAII:  set a long double to its absolute value; then on destruction,
// adjust the sign of a rational object to be the original sign of the
// second ctor argument.  (Used only in init_floating().)
//
class sign_setter
{
    bignum::rational* pr;
    bool neg;
public:
    sign_setter(bignum::rational* rat, long double& val)
      : pr(rat), neg(val < 0.0L)
    {
        if (neg)
        {
            val = -val;
        }
    }
    ~sign_setter() noexcept
    {
        if (neg)
        {
            pr->negate();
        }
    }
    sign_setter(const sign_setter&) = delete;
    sign_setter(sign_setter&&) = delete;
    sign_setter& operator=(const sign_setter&) = delete;
    sign_setter& operator=(sign_setter&&) = delete;
};

} // anonymous namespace

namespace bignum {

//
// Private members:
//

const rational::foo rational::bar;

//
// Conversion from C-style strings:
//
void rational::init_string(const char* s, int radix, const char** endptr)
{
    if (s == nullptr)
    {
        throw std::invalid_argument("Conversion to rational from nullptr");
    }

    bool isneg = false;
    if (*s == '-')
    {
        isneg = true;
        ++s;
    }
    else if (*s == '+')
    {
        ++s;
    }

    if (radix != 8 && radix != 10 && radix != 16)
    {
        if (*s == '0')
        {
            ++s;
            if (std::tolower(*s) == 'x')
            {
                radix = 16;
                ++s;
            }
            else
            {
                radix = 8;
            }
        }
        else
        {
            radix = 10;
        }
    }

    detail::parse_return retval = parse(s, radix); // in rational_parse.cpp

    if (retval.error)
    {
        throw std::invalid_argument(
            "Parse error converting string to rational");
    }
    if (retval.got_den && retval.den.is_zero())
    {
        throw std::invalid_argument(
            "Converting string with zero denominator to rational");
    }

    //
    // Success:
    //
    num = move(retval.num);
    if (isneg)
    {
        num.negate();
    }

    if (retval.got_den) // we got a '/'
    {
        den = move(retval.den);
        normalize();
    }
    else // no '/', but there might have been a '.'
    {
        int exp = retval.frac_digs + retval.exponent;
        if (exp < 0)
        {
            den = raise(static_cast<unsigned>(radix), -exp);
            normalize();
        }
        else
        {
            if (exp > 0)
            {
                num *= integer(raise(static_cast<unsigned>(radix), exp));
            }
            den.set_to_one();
            isnorm = true;
        }
    }

    if (endptr != nullptr)
    {
        *endptr = retval.term;
    }
}

//
// Conversion from std::strings:
//
void rational::init_string(const string& val, int radix, std::size_t* term)
{
    const char* beg = val.c_str();
    const char* end = nullptr;
    init_string(beg, radix, &end);
    if (term != nullptr)
    {
        *term = static_cast<std::size_t>(end - beg);
    }
}

//
// Exact conversion from floating point types
// (precondition val >= 0, statically proveable):
//
void rational::init_exact(long double val)
{
    int exp;
    long double mant = std::frexp(val, &exp);

    while (mant != std::floor(mant))
    {
        mant *= FLT_RADIX;
        --exp;
    }
    // mant is now an integer value,
    // and exp has been adjusted accordingly.

    num = mant;
    den.set_to_one();

    if (exp < 0)
    {
      #if FLT_RADIX == 2 // almost everybody these days
        den <<= -exp;
        // den is a power of 2, so...
        if (num.is_even())
        {
            normalize();
        }
      #elif FLT_RADIX == 16 // IBM mainframes, I've heard
        den <<= 4 * -exp;
        normalize();
      #else // probably never, but just in case...
        den =
          move(integer(std::pow(static_cast<long double>(FLT_RADIX), -exp)));
        normalize();
      #endif
    }
    else
    {
        isnorm = true; // because den == 1
        if (exp > 0)
        {
          #if FLT_RADIX == 2
            num <<= exp;
          #elif FLT_RADIX == 16
            num <<= 4 * exp;
          #else
            num *= integer(std::pow(static_cast<long double>(FLT_RADIX), exp));
          #endif
        }
    }
}

//
// Conversion from floating point types:
//
void rational::init_floating(long double val, long double err)
{
    if (!std::isfinite(val))
    {
        throw std::invalid_argument(
            "Can't convert non-finite floating point to rational");
    }
    if (val == 0.0L)
    {
        set_to_zero();
        return;
    }

    sign_setter RAII(this, val);

    if (!std::isfinite(err))
    {
        init_exact(val);
        return;
    }
    // else continued fractions (Knuth, 4.5.3):

    long double max_error = std::fabs(val * err);

    long double val0 = val; // current fraction term

    integer int0 = integer(val0);

    integer num0 = int0,  // current approximation
            den0 = 1U;    // first guess:  int(val) / 1

    integer num1 = 1U, num2; // previous and 2nd-previous numerator
    integer den1 = 0U, den2; // previous and 2nd-previous denominator

    long double err0 = std::fabs(val0 - static_cast<long double>(int0));

    while (err0 > max_error)
    {
        val0 = 1.0 / (val0 - static_cast<long double>(int0));
        if (std::isinf(val0))
        {
            break; // the best we can do
        }
        int0 = integer(val0);

        num2 = num1;
        num1 = num0;
        num0 = int0 * num1 + num2;

        den2 = den1;
        den1 = den0;
        den0 = int0 * den1 + den2;

        long double err1 = err0;
        err0 = std::fabs(
         val - static_cast<long double>(num0) / static_cast<long double>(den0));

        if (err0 >= err1) // no longer converging
        {
            break; // the best we can do
        }
    }

    num = move(num0);
    den = move(den0);
    isnorm = true; // continued fractions guarantee that
}

//
// Conversions from integers:
//
void rational::init_integer(const char* funcname)
{
    if (den.is_zero())
    {
        string msg(funcname); // "rational" or "assign"
        msg.append("(integer,integer)");
        div_by_zero(msg.c_str());
    }
    fix_sign();
    normalize();
}

[[noreturn]] void rational::div_by_zero(const char* where)
{
    string why("Division by zero in ");
    why.append(where);
    throw std::domain_error(why);
}

//
// Public members:
//

rational::rational(const decimal& val)
  : num(move(val.rawval().to_integer())), den()
{
    int sc = val.current_scale(); // number of digits after decimal point
    if (sc > 0)
    {
        den = raise(10U, sc);
        normalize();
    }
    else
    {
        if (sc < 0)
        {
            num *= integer(raise(10U, -sc));
        }
        den.set_to_one();
        isnorm = true;
    }
}

string rational::to_string(int radix) const
{
    rational temp(*this);
    if (!temp.isnorm)
    {
        temp.normalize();
    }
    string retval(move(temp.num.to_string(radix)));
    retval.append(1, '/');
    retval.append(move(temp.den.to_string(radix)));
    return retval;
}

int rational::compare(const rational& rhs) const
{
    return (this->num * rhs.den).compare(rhs.num * this->den);
}

rational& rational::normalize()
{
    integer gcdval(move(gcd(num, den)));
    if (!gcdval.is_one())
    {
        num /= gcdval;
        den /= gcdval;
    }
    isnorm = true;
    return *this;
}

rational& rational::operator+=(const rational& rhs)
{
    if (!rhs.is_zero())
    {
        if (this->is_zero())
        {
            *this = rhs;
        }
        else if (&rhs == this)
        {
            num += num; // integer += guards against aliasing
            isnorm = false;
        }
        else
        {
            num = this->num * rhs.den + rhs.num * this->den;
            if (num.is_zero())
            {
                den.set_to_one();
                isnorm = true;
            }
            else
            {
                this->den *= rhs.den;
                isnorm = false;
            }
        }
    }
    return *this;
}

rational& rational::operator-=(const rational& rhs)
{
    if (!rhs.is_zero())
    {
        if (this->is_zero())
        {
            *this = rhs;
            num.negate();
        }
        else if (&rhs == this)
        {
            this->clear();
        }
        else
        {
            num = this->num * rhs.den - rhs.num * this->den;
            if (num.is_zero())
            {
                den.set_to_one();
                isnorm = true;
            }
            else
            {
                this->den *= rhs.den;
                isnorm = false;
            }
        }
    }
    return *this;
}

rational& rational::operator*=(const rational& rhs)
{
    if (!this->is_zero())
    {
        if (rhs.is_zero())
        {
            this->clear();
        }
        else // integer *= guards against aliasing
        {
            this->num *= rhs.num;
            this->den *= rhs.den;
            isnorm = false;
        }
    }
    return *this;
}

rational& rational::operator/=(const rational& rhs)
{
    if (!rhs.is_zero())
    {
        if (&rhs == this)
        {
            this->set_to_one();
        }
        else if (!this->is_zero())
        {
            this->num *= rhs.den;
            this->den *= rhs.num;
            fix_sign();
            isnorm = false;
        }
        return *this;
    }
    div_by_zero("operator/=(rational)");
}

//
// Non-members:
//

rational round(const rational& val, rounding rnd)
{
    rational temp(val);
    if (!temp.is_norm())
    {
        temp.normalize();
    }
    if (temp.denom().is_one())
    {
        return temp; // it's already an integer
    }

    bool neg = temp.is_neg();

    integer quot(temp.numer());
    quot /= temp.denom(); // truncates toward zero

    //
    // Whether the result is <, ==, or > n/2 (not needed for all_to...):
    //
    bool eq = false;
    bool lt = false;
    bool gt = false;
    if (rnd >= tie_to_neg_inf)
    {
        //
        // Pathological coupling:  any tie_to... > any all_to...
        //
        eq = temp.denom().compare(2) == 0;
        lt = !eq && abs(temp.numer()) % temp.denom() < temp.denom() / 2;
        gt = !eq && !lt;
    }

    switch (rnd)
    {
        case all_to_neg_inf:
            if (neg)
            {
                --quot;
            }
            break;
        case all_to_pos_inf:
            if (!neg)
            {
                ++quot;
            }
            break;
        case all_to_zero:
            break;
        case all_away_zero:
            if (neg)
            {
                --quot;
            }
            else
            {
                ++quot;
            }
            break;
        case all_to_odd:
            if (!quot.is_odd())
            {
                if (neg)
                {
                    --quot;
                }
                else
                {
                    ++quot;
                }
            }
            break;
        case all_to_even:
            if (quot.is_odd())
            {
                if (neg)
                {
                    --quot;
                }
                else
                {
                    ++quot;
                }
            }
            break;

        case tie_to_neg_inf:
            if (neg && !lt)
            {
                --quot;
            }
            else if (!neg & gt)
            {
                ++quot;
            }
            break;
        case tie_to_pos_inf:
            if (!neg && !lt)
            {
                ++quot;
            }
            else if (neg && lt)
            {
                --quot;
            }
            break;
        case tie_to_zero:
            if (gt)
            {
                if (neg)
                {
                    --quot;
                }
                else
                {
                    ++quot;
                }
            }
            break;
        case tie_away_zero:
            if (neg && !lt)
            {
                --quot;
            }
            else if (!neg && !lt)
            {
                ++quot;
            }
            break;
        case tie_to_odd:
            if (gt || eq && !quot.is_odd())
            {
                if (neg)
                {
                    --quot;
                }
                else
                {
                    ++quot;
                }
            }
            break;
        case tie_to_even:
            if (gt || eq && quot.is_odd())
            {
                if (neg)
                {
                    --quot;
                }
                else
                {
                    ++quot;
                }
            }
            break;
        default:
            string msg("Invalid rounding mode ");
            msg.append(std::to_string(static_cast<int>(rnd)));
            throw std::logic_error(msg);
    }

    temp = move(rational(move(quot)));
    return temp;
}

rational modf(const rational& val, rational* intptr)
{
    rational temp(move(trunc(val)));
    if (intptr != nullptr)
    {
        *intptr = temp;
    }
    return val - temp;
}

rational remainder(const rational& dividend,
                   const rational& divisor,
                   rounding rnd)
{
    rational temp(dividend);
    temp /= divisor;
    temp = move(round(temp, rnd));
    temp *= divisor;
    // temp = dividend - temp:
    temp.negate();    
    temp += dividend;
    return temp;
}

rational& rational::pow(int exp)
{
    rational result;
    result.set_to_one();

    if (exp != 0)
    {
        rational temp(*this);
        unsigned x = std::abs(exp);

        for (;;) // Knuth, 4.6.3
        {
            if ((x & 1U) != 0U)
            {
                result *= temp;
            }

            if ((x >>= 1U) == 0U)
            {
                break;
            }

            temp *= temp;
        }

        if (exp < 0)
        {
            result.invert();
        }
    }

    return *this = move(result);
}

} // namespace bignum

// End of rational.cpp
