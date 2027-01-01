//
// rational.hpp
//
// Bill Seymour, 2026-05-06
//
// Copyright Bill Seymour 2026.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// This is the header for an open-source rational number.
//

#ifndef RATIONAL_HPP_INCLUDED
#define RATIONAL_HPP_INCLUDED

#ifdef BIGNUM_NO_IO_OPERATORS
  #define INTEGER_NO_IO_OPERATORS
  #define DECIMAL_NO_IO_OPERATORS
  #define RATIONAL_NO_IO_OPERATORS
#endif

#include "decimal.hpp" // #includes integer.hpp which, in turn,
                       // #includes everything we need for this header

namespace bignum {

namespace detail {

//
// For parsing the strings passed to rational::init_string() which,
// in turn, is called during construction and assignment from strings:
//
struct parse_return final
{
    integer num, den;
    integer* pval = &num;
    int exponent = 0, frac_digs = 0;
    bool got_den = false, negexp = false, error = false;
    const char* term = nullptr;
};

} // namespace detail

class rational final
{
    integer num, den;
    bool isnorm;

    //
    // Since we guarantee that the denominator is always greater than zero,
    // the sign of the rational is just the sign of its numerator; but
    // there are a few places where we could get a negative denominator;
    // and we need to fix that to enforce the den > 0 guarantee:
    //
    void fix_sign() noexcept
    {
        if (den.is_neg())
        {
            num.negate();
            den.negate();
        }
    }

    //
    // Helpers for conversions:
    //
    void init_exact(long double);
    void init_floating(long double, long double);
    void init_integer(const char*);
    void init_string(const char*, int, const char**);
    void init_string(const std::string&, int, std::size_t*);

    // called by init_string(const char*, ...):
    detail::parse_return parse(const char*, int); // in rational_parse.cpp

    //
    // Throws a domain_error exception:
    //
    [[noreturn]] static void div_by_zero(const char*);

public:
    //
    // Special member functions and swap():
    //
    rational() : num(), den(1U), isnorm(true) { }

    ~rational() = default;

    rational(const rational&) = default;
    rational(rational&&) = default;

    rational& operator=(const rational&) = default;
    rational& operator=(rational&&) = default;

    void swap(rational& other) noexcept(noexcept(num.swap(other.num)))
    {
        num.swap(other.num);
        den.swap(other.den);
        std::swap(isnorm, other.isnorm);
    }

    //
    // Conversion from one or two built-in integers:
    //
    // We can't just use enable_if<...,built-in-type> in the one-arg ctor
    // because of ambiguity with both the two-arg version and conversions
    // from floating point types, so we'll use a private class type.
    //
private:
    struct foo { };
    static const foo bar;
public:
    template<typename I>
    rational(I val,
      typename std::enable_if<std::is_integral<I>::value,foo>::type = bar)
      : num(val), den(1U), isnorm(true) { }

private:
    template<typename T, typename U>
    struct both_int : std::integral_constant<bool,
        std::is_integral<T>::value && std::is_integral<U>::value> { };
public:
    template<typename N, typename D>
    rational(N nval, D dval,
      typename std::enable_if<both_int<N,D>::value,int>::type = 0)
      : num(nval), den(dval)
    {
        if (dval == 0)
        {
            div_by_zero("rational(intT,intT)");
        }
        fix_sign();
        normalize();
    }

    //
    // We'll also allow explicit conversions from integers:
    //
    explicit rational(const integer& val)
      : num(val), den(1U), isnorm(true) { }
    explicit rational(integer&& val)
      : num(std::move(val)), den(1U), isnorm(true) { }

    rational(const integer& nval, const integer& dval)
      : num(nval), den(dval)
    {
        init_integer("rational");
    }
    rational(const integer& nval, integer&& dval)
      : num(nval), den(std::move(dval))
    {
        init_integer("rational");
    }
    rational(integer&& nval, const integer& dval)
      : num(std::move(nval)), den(dval)
    {
        init_integer("rational");
    }
    rational(integer&& nval, integer&& dval)
      : num(std::move(nval)), den(std::move(dval))
    {
        init_integer("rational");
    }

    //
    // Explicit conversion from floating point types and decimals:
    //
    template<typename F>
    explicit rational(F val, long double err = 0.0,
      typename std::enable_if<std::is_floating_point<F>::value,int>::type = 0)
      : num(), den()
    {
        init_floating(static_cast<long double>(val), err);
    }

    explicit rational(const decimal&);

    //
    // Explicit conversion from strings:
    //
    explicit rational(const char* val,
                      int radix = 10,
                      const char** end = nullptr)
      : num(), den()
    {
        init_string(val, radix, end);
    }
    explicit rational(const std::string& val,
                      int radix = 10,
                      std::size_t* term = nullptr)
      : num(), den()
    {
        init_string(val, radix, term);
    }

    //
    // Assignment:
    //
    template<typename I>
    typename std::enable_if<std::is_integral<I>::value,rational>::type&
    operator=(I val)
    {
        num = val;
        den.set_to_one();
        isnorm = true;
        return *this;
    }
    template<typename N, typename D>
    typename std::enable_if<both_int<N,D>::value,rational>::type&
    assign(N nval, D dval)
    {
        if (dval == 0)
        {
            div_by_zero("assign(intT,intT)");
        }
        num = nval;
        den = dval;
        fix_sign();
        return normalize();
    }
    rational& assign(const integer& val)
    {
        num = val;
        den.set_to_one();
        isnorm = true;
        return *this;
    }
    rational& assign(integer&& val)
    {
        num = std::move(val);
        den.set_to_one();
        isnorm = true;
        return *this;
    }

    rational& assign(const integer& nval, const integer& dval)
    {
        num = nval;
        den = dval;
        init_integer("assign");
        return *this;
    }
    rational& assign(const integer& nval, integer&& dval)
    {
        num = nval;
        den = std::move(dval);
        init_integer("assign");
        return *this;
    }
    rational& assign(integer&& nval, const integer& dval)
    {
        num = std::move(nval);
        den = dval;
        init_integer("assign");
        return *this;
    }
    rational& assign(integer&& nval, integer&& dval)
    {
        num = std::move(nval);
        den = std::move(dval);
        init_integer("assign");
        return *this;
    }

    template<typename F>
    typename std::enable_if<std::is_floating_point<F>::value,rational>::type&
    assign(F val, long double err = 0.0)
    {
        init_floating(static_cast<long double>(val), err);
        return *this;
    }

    rational& assign(const decimal& val)
    {
        return *this = rational(val);
    }

    rational& assign(const char* val,
                     int radix = 10,
                     const char** end = nullptr)
    {
        init_string(val, radix, end);
        return *this;
    }
    rational& assign(const std::string& val,
                     int radix = 10,
                     std::size_t* term = nullptr)
    {
        init_string(val, radix, term);
        return *this;
    }

    //
    // Observers:
    //
    const integer& numer() const noexcept
    {
        return num;
    }
    const integer& denom() const noexcept
    {
        return den;
    }

    bool is_zero() const noexcept
    {
        return num.is_zero();
    }
    bool is_neg() const noexcept
    {
        return num.is_neg();
    }
    bool is_pos() const noexcept
    {
        return num.is_pos();
    }
    bool is_one() const
    {
        return bignum::abs(num) == den;
    }
    bool is_one(bool n) const
    {
        return is_neg() == n && is_one();
    }
    bool is_norm() const noexcept
    {
        return isnorm;
    }

    integer to_integer(rounding = all_to_zero) const;

    decimal to_decimal(decimal::scale_type sc = decimal::floating_scale,
                       rounding rnd = decimal::default_rounding) const
    {
        decimal retval(num, sc, rnd);
        retval /= decimal(den);
        return retval;
    }

    explicit operator bool() const noexcept
    {
        return !num.is_zero();
    }

private:
    template<typename T> [[noreturn]] static void throw_ovfl()
    {
        throw_overflow("rational", types::name<T>::value);
    }

    template<typename T> T to_int_type() const
    {
        try
        {
            return static_cast<T>(num / den);
        }
        catch (const std::overflow_error&)
        {
            ; // overflow casting integer, just fall through
        }
        throw_ovfl<T>();
    }
public:
    explicit operator char() const
    {
        return to_int_type<char>();
    }
    explicit operator signed char() const
    {
        return to_int_type<signed char>();
    }
    explicit operator unsigned char() const
    {
        return to_int_type<unsigned char>();
    }
    explicit operator short() const
    {
        return to_int_type<short>();
    }
    explicit operator unsigned short() const
    {
        return to_int_type<unsigned short>();
    }
    explicit operator int() const
    {
        return to_int_type<int>();
    }
    explicit operator unsigned int() const
    {
        return to_int_type<unsigned int>();
    }
    explicit operator long() const
    {
        return to_int_type<long>();
    }
    explicit operator unsigned long() const
    {
        return to_int_type<unsigned long>();
    }
    explicit operator long long() const
    {
        return to_int_type<long long>();
    }
    explicit operator unsigned long long() const
    {
        return to_int_type<unsigned long long>();
    }
private:
    template<typename T> T to_flt_type() const
    {
        try
        {
            return static_cast<T>(to_decimal());
        }
        catch (const std::overflow_error&)
        {
            ; // overflow casting decimal, just fall through
        }
        throw_ovfl<T>();
    }
public:
    explicit operator float() const
    {
        return to_flt_type<float>();
    }
    explicit operator double() const
    {
        return to_flt_type<double>();
    }
    explicit operator long double() const
    {
        return to_flt_type<long double>();
    }

    std::string to_string(int = 10) const;

    int compare(const rational&) const;

    int signum() const noexcept
    {
        return is_neg() ? -1 : is_zero() ? 0 : +1;
    }

    //
    // Mutators:
    //
    void clear()
    {
        num.clear();
        den.set_to_one();
        isnorm = true;
    }
    rational& set_to_zero()
    {
        clear();
        return *this;
    }

    rational& set_to_one(bool neg = false)
    {
        num.set_to_one(neg);
        den.set_to_one();
        isnorm = true;
        return *this;
    }

    rational& negate() noexcept
    {
        num.negate(); // integer::negate() does the test for zero
        return *this;
    }

    rational& abs() noexcept
    {
        num.abs();
        return *this;
    }

    rational& invert()
    {
        if (!num.is_zero())
        {
            num.swap(den);
            fix_sign();
            return *this;
        }
        div_by_zero("invert()");
    }

    rational& normalize();

    rational& pow(int);
    rational& sqr()
    {
        rational temp(*this);
        return *this *= temp;
    }

    //
    // Arithmetic operators:
    //
    rational& operator++()
    {
        num += den;
        return *this;
    }
    rational& operator--()
    {
        num -= den;
        return *this;
    }

    rational operator++(int)
    {
        rational temp(*this);
        num += den;
        return temp;
    }
    rational operator--(int)
    {
        rational temp(*this);
        num -= den;
        return temp;
    }

    rational& operator+=(const rational&);
    rational& operator-=(const rational&);
    rational& operator*=(const rational&);
    rational& operator/=(const rational&);

    //
    // Heap usage:
    //
    std::size_t size() const noexcept
    {
        return num.size() + den.size();
    }
    std::size_t capacity() const noexcept
    {
        return num.capacity() + den.capacity();
    }
    void shrink_to_fit()
    {
        num.shrink_to_fit();
        den.shrink_to_fit();
    }
};

//
// Non-member functions:
//
using std::swap;
inline void swap(rational& lhs, rational& rhs) noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

inline std::string to_string(const rational& val, int radix = 10)
{
    return val.to_string(radix);
}

inline rational reciprocal(const rational& val)
{
    rational temp(val);
    temp.invert();
    return temp;
}

//
// We don't have NaNs or infinities, so rationals are strongly ordered.
//
inline bool operator==(const rational& lhs, const rational& rhs)
{
    return lhs.compare(rhs) == 0;
}
inline bool operator!=(const rational& lhs, const rational& rhs)
{
    return lhs.compare(rhs) != 0;
}
inline bool operator<(const rational& lhs, const rational& rhs)
{
    return lhs.compare(rhs) < 0;
}
inline bool operator>(const rational& lhs, const rational& rhs)
{
    return lhs.compare(rhs) > 0;
}
inline bool operator<=(const rational& lhs, const rational& rhs)
{
    return lhs.compare(rhs) <= 0;
}
inline bool operator>=(const rational& lhs, const rational& rhs)
{
    return lhs.compare(rhs) >= 0;
}

//
// Non-member operators:
//
inline rational operator+(const rational& rhs)
{
    return rhs;
}
inline rational operator-(const rational& rhs)
{
    rational temp(rhs);
    temp.negate();
    return temp;
}

inline rational operator+(const rational& lhs, const rational& rhs)
{
    rational temp(lhs);
    temp += rhs;
    return temp;
}
inline rational operator-(const rational& lhs, const rational& rhs)
{
    rational temp(lhs);
    temp -= rhs;
    return temp;
}
inline rational operator*(const rational& lhs, const rational& rhs)
{
    rational temp(lhs);
    temp *= rhs;
    return temp;
}
inline rational operator/(const rational& lhs, const rational& rhs)
{
    rational temp(lhs);
    temp /= rhs;
    return temp;
}

//
// A few <cmath>-like functions:
//
inline rational abs(const rational& val)
{
    rational temp(val);
    temp.abs();
    return temp;
}

//
// We'll pass a rounding mode to bignum::round() and then use that to implement
// several other functions.  The default, tie_away_zero, mimics std::round().
// The rounding enum is defined in bignum_common.hpp #included by integer.hpp.
//
rational round(const rational&, rounding = tie_away_zero);

//
// We had to move the following definition until after the round(rational...)
// declaration in order for ADL to add it to the overload set.
//
inline integer rational::to_integer(rounding rnd) const
{
    return std::move(round(*this, rnd).num);
}

inline rational ceil(const rational& val)
{
    return round(val, all_to_pos_inf);
}

inline rational floor(const rational& val)
{
    return round(val, all_to_neg_inf);
}

inline rational trunc(const rational& val)
{
    return round(val, all_to_zero);
}

inline rational rint(const rational& val)
{
    return round(val, tie_to_even);
}

rational modf(const rational&, rational* = nullptr);

//
// We'll also allow passing a rounding mode to remainder().
// tie_to_even mimics std::remainder().
//
rational remainder(const rational&, const rational&, rounding = tie_to_even);

inline rational fmod(const rational& x, const rational& y)
{
    return remainder(x, y, all_to_zero);
}

inline rational pow(const rational& val, int exp)
{
    rational temp(val);
    temp.pow(exp);
    return temp;
}

inline rational sqr(const rational& val)
{
    rational temp(val);
    temp *= val;
    return temp;
}

inline rational copysign(const rational& lhs, const rational& rhs)
{
    rational temp(lhs);
    if (lhs.is_neg() != rhs.is_neg())
    {
        temp.negate();
    }
    return temp;
}

} // namespace bignum

#ifndef RATIONAL_NO_IO_OPERATORS
  #include "rational_io.hpp"
#endif

#endif // RATIONAL_HPP_INCLUDED
