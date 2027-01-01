//
// decimal.hpp
//
// Bill Seymour, 2026-05-06
//
// Copyright Bill Seymour 2026.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// This is the header file for a big decimal type
// implemented as a sign-magnitude, little-endian
// deque<signed char> that holds BCD nybbles.
//
// Non-inline functions are defined in decimal.cpp.
//

#ifndef DECIMAL_HPP_INCLUDED
#define DECIMAL_HPP_INCLUDED

#ifdef BIGNUM_NO_IO_OPERATORS
  #ifndef DECIMAL_NO_IO_OPERATORS
    #define DECIMAL_NO_IO_OPERATORS
  #endif
  #ifndef INTEGER_NO_IO_OPERATORS
    #define INTEGER_NO_IO_OPERATORS
  #endif
#endif

#include "integer.hpp"  // already #includes everything we need except:
#include <cmath>
#include <deque>

#ifndef DECIMAL_MAX_DIGS
#define DECIMAL_MAX_DIGS 38
#endif

namespace bignum {

class decimal final
{
public:
    using scale_type = int;
    static constexpr scale_type floating_scale = INT_MIN;
    static constexpr rounding default_rounding = tie_to_even;
    static constexpr rounding bankers_rounding = tie_away_zero;
    static constexpr int max_digs = DECIMAL_MAX_DIGS;

private:
//
// In this prototype, the absolute value is just a deque<signed char>
// with each element holding a single BCD digit.
//
    using elem_type = signed char;
    using absval    = std::deque<elem_type>;
    using iter      = absval::iterator;
    using citer     = absval::const_iterator;
    using riter     = absval::reverse_iterator;
    using criter    = absval::const_reverse_iterator;

    absval val;
    bool neg = false;
    scale_type this_scale = 0, user_scale = 0;
    rounding rnd = default_rounding;

public:
    decimal() { }

    // All other special member functions default.

    explicit decimal(rounding r, scale_type s = 0)
      : user_scale(s), rnd(r) { }

    void trim_trailing_zeros() noexcept
    {
        // NB:  little-endian
        while (!val.empty() && 0 == val.front())
        {
            val.pop_front();
            --this_scale;
        }
        if (val.empty())
        {
            neg = false;
            this_scale = 0;
        }
    }
    void trim_all_zeros() noexcept
    {
        while (!val.empty() && 0 == val.back())
        {
            val.pop_back();
        }
        trim_trailing_zeros();
    }

    void swap(decimal& other) noexcept(noexcept(val.swap(other.val)))
    {
        val.swap(other.val);
        std::swap(neg, other.neg);
        std::swap(this_scale, other.this_scale);
        std::swap(user_scale, other.user_scale);
        std::swap(rnd, other.rnd);
    }

    void clear() noexcept
    {
        val.clear();
        neg = false;
        this_scale = 0;
    }
    void all_clear() noexcept
    {
        clear();
        user_scale = 0;
        rnd = default_rounding;
    }

//
// Implicit conversions from fundamental arithmetic types:
//
private:
    void init(long long);
    void init(unsigned long long);
    void init(long double);
public:
    template<typename T>
    decimal(T value,
            scale_type s = 0,
            rounding r = default_rounding,
            typename std::enable_if<traits::is_sgn<T>::value,int>::type = 0)
      : user_scale(s), rnd(r)
    {
        init(static_cast<long long>(value));
    }
    template<typename T>
    decimal(T value,
            scale_type s = 0,
            rounding r = default_rounding,
            typename std::enable_if<traits::is_uns<T>::value,int>::type = 0)
      : user_scale(s), rnd(r)
    {
        init(static_cast<unsigned long long>(value));
    }
    template<typename T>
    decimal(T value,
            scale_type s = 0,
            rounding r = all_to_zero,
            typename std::enable_if<traits::is_bool<T>::value,int>::type = 0)
      : user_scale(s), rnd(r)
    {
        if (value)
        {
            val.assign(1, 1);
        }
    }
    template<typename T>
    decimal(T value,
            scale_type s = floating_scale,
            rounding r = default_rounding,
            typename std::enable_if<traits::is_flt<T>::value,int>::type = 0)
      : user_scale(s), rnd(r)
    {
        init(static_cast<long double>(value));
    }

//
// Explicit conversions from C-style strings and std::strings:
//
private:
    void init(const char*, const char**);
public:
    explicit decimal(const char* value,
                     rounding r = default_rounding,
                     const char** termptr = nullptr) : rnd(r)
    {
        init(value, termptr); // infers the scale from the string
    }
    explicit decimal(const std::string& value,
                     rounding r = default_rounding,
                     std::size_t* termpos = nullptr) : rnd(r)
    {
        const char* beg = value.c_str();
        const char* end = beg;
        init(beg, &end);
        if (termpos != nullptr)
        {
            *termpos = static_cast<std::size_t>(end - beg);
        }
    }

//
// We might want to construct a decimal from an integer.
//
    explicit decimal(const integer&,
                     scale_type = 0,
                     rounding = default_rounding);

//
// Assignment:
//
    template<typename T>
    typename std::enable_if<std::is_arithmetic<T>::value,decimal>::type&
    operator=(T arg)
    {
        return *this = decimal(arg);
    }
    template<typename T>
    typename std::enable_if<traits::is_sgn<T>::value,decimal>::type&
    assign(T arg, scale_type s = 0, rounding r = default_rounding)
    {
        return *this = decimal(arg, s, r);
    }
    template<typename T>
    typename std::enable_if<traits::is_uns<T>::value,decimal>::type&
    assign(T arg, scale_type s = 0, rounding r = default_rounding)
    {
        return *this = decimal(arg, s, r);
    }
    template<typename T>
    typename std::enable_if<traits::is_bool<T>::value,decimal>::type&
    assign(T arg, scale_type s = 0, rounding r = all_to_zero)
    {
        return *this = decimal(arg, s, r);
    }
    template<typename T>
    typename std::enable_if<traits::is_flt<T>::value,decimal>::type&
    assign(T arg, scale_type s = floating_scale, rounding r = default_rounding)
    {
        return *this = decimal(arg, s, r);
    }

    decimal& assign(const char* value,
                    rounding r = default_rounding,
                    const char** termptr = nullptr)
    {
        return *this = decimal(value, r, termptr);
    }
    decimal& assign(const std::string& value,
                    rounding r = default_rounding,
                    std::size_t* termpos = nullptr)
    {
        return *this = decimal(value, r, termpos);
    }

    decimal& assign(const integer& value,
                    scale_type s = 0,
                    rounding r = default_rounding)
    {
        return *this = decimal(value, s, r);
    }

//
// Getters and setters for the scale and the rounding mode:
//
    scale_type scale() const noexcept
    {
        return user_scale;
    }
    scale_type current_scale() const noexcept
    {
        return this_scale;
    }
    bool isfloat() const noexcept
    {
        return user_scale == floating_scale;
    }

    void set_user_scale(scale_type s) noexcept
    {
        user_scale = s;
    }
    void adjust_scale_by(scale_type i) noexcept
    {
        this_scale += i;
    }
    void change_scale_to(scale_type s) noexcept
    {
        this_scale = s;
    }

    rounding get_rounding() const noexcept
    {
        return rnd;
    }
    void set_rounding(rounding r) noexcept
    {
        rnd = r;
    }

//
// Observers:
//
    bool isneg() const noexcept
    {
        return neg;
    }
    bool ispos() const noexcept
    {
        return !val.empty() && !isneg();
    }
    bool iszero() const noexcept
    {
        return val.empty();
    }
    bool isone() const noexcept
    {
        return val.size() == 1 && val[0] == 1;
    }
    bool isone(bool n) const noexcept
    {
        return neg == n && isone();
    }

    decimal rawval() const
    {
        decimal temp(*this);
        temp.this_scale = 0;
        return temp;
    }

    int signum() const noexcept
    {
        return iszero() ? 0 : isneg() ? -1 : +1;
    }

//
// Conversions to other types:
//
    integer to_integer(rounding = all_to_zero) const;

    std::string to_string(int, bool sci = false) const;
    std::string to_string(bool sci = false) const;

    explicit operator bool() const noexcept
    {
        return !iszero();
    }

private:
    template<typename T> [[noreturn]] static void throw_ovfl()
    {
        throw_overflow("decimal", types::name<T>::value);
    }

    template<typename T>
    T to_number(typename std::enable_if<traits::is_int<T>::value,int>::type = 0)
      const
    {
        try
        {
            // The cast is operator T() in integer.hpp.
            return static_cast<T>(to_integer());
        }
        catch (const std::overflow_error&)
        {
            // to_integer won't overflow, but the cast might;
            // so change "integer" to "decimal".
            throw_ovfl<T>();
        }
    }
public:
    explicit operator char() const
    {
        return to_number<char>();
    }
    explicit operator signed char() const
    {
        return to_number<signed char>();
    }
    explicit operator unsigned char() const
    {
        return to_number<unsigned char>();
    }
    explicit operator short() const
    {
        return to_number<short>();
    }
    explicit operator unsigned short() const
    {
        return to_number<unsigned short>();
    }
    explicit operator int() const
    {
        return to_number<int>();
    }
    explicit operator unsigned int() const
    {
        return to_number<unsigned int>();
    }
    explicit operator long() const
    {
        return to_number<long>();
    }
    explicit operator unsigned long() const
    {
        return to_number<unsigned long>();
    }
    explicit operator long long() const
    {
        return to_number<long long>();
    }
    explicit operator unsigned long long() const
    {
        return to_number<unsigned long long>();
    }

    long double to_long_double() const noexcept;
private:
    template<typename T>
    T to_number(typename std::enable_if<traits::is_flt<T>::value,int>::type = 0)
      const
    {
        errno = 0;
        long double ld = to_long_double();
        if (errno == 0 && ld != HUGE_VALL &&
            ld <= std::numeric_limits<T>::max() &&
            ld >= std::numeric_limits<T>::min())
        {
            return static_cast<T>(ld);
        }
        throw_ovfl<T>();
    }
public:
    explicit operator float() const
    {
        return to_number<float>();
    }
    explicit operator double() const
    {
        return to_number<double>();
    }
    explicit operator long double() const
    {
        return to_number<long double>();
    }

//
// Mutators:
//
    decimal& set_to_zero() noexcept
    {
        clear();
        return *this;
    }
    decimal& set_to_one(bool n = false)
    {
        val.assign(1, 1);
        neg = n;
        this_scale = 0;
        return *this;
    }

    decimal& negate() noexcept
    {
        if (!iszero())
        {
            neg = !neg;
        }
        return *this;
    }

    decimal& abs() noexcept
    {
        neg = false;
        return *this;
    }

    decimal& reciprocal()
    {
        decimal temp;
        temp.set_to_one();
        temp /= *this;
        return *this = std::move(temp);
    }

    decimal& pow(int);
    decimal& sqr()
    {
        decimal temp(*this);
        return *this *= temp;
    }

private:
    void inc();
    void do_round(int, rounding);
public:
    decimal& round(int digs, rounding r)
    {
        do_round(digs, r);
        return *this;
    }
    decimal& round(int digs)
    {
        do_round(digs, rnd);
        return *this;
    }
    decimal& round()
    {
        if (!isfloat())
        {
            int digs = val.size() + user_scale - this_scale;
            if (digs > max_digs)
            {
                digs = max_digs;
            }
            do_round(digs, rnd);
        }
        return *this;
    }

//
// Comparisons:
//
private:
    using aligned_digits = std::pair<absval,absval>;
    aligned_digits align_digits(const decimal& rhs) const;
    static int cmp(const absval&, const absval&) noexcept;
    static int raw_cmp(const absval&, const absval&);
public:
    int compare(const decimal&) const noexcept;

//
// Arithmetic:
//
private:
    void do_inc_dec(bool);
public:
    decimal& operator++()
    {
        do_inc_dec(false);
        return *this;
    }
    decimal& operator--()
    {
        do_inc_dec(true);
        return *this;
    }

    decimal operator++(int)
    {
        decimal temp(*this);
        do_inc_dec(false);
        return temp;
    }
    decimal operator--(int)
    {
        decimal temp(*this);
        do_inc_dec(true);
        return temp;
    }

private:
    static void add(absval&, const absval&);
    static void sub(absval&, const absval&);
public:
    decimal& operator+=(const decimal&);
    decimal& operator-=(const decimal&);

private:
    static void mul_part(absval&, elem_type);
    static void mul(absval&, const absval&);
public:
    decimal& operator*=(const decimal&);

private:
    static elem_type div_part(absval&, const absval&, elem_type, elem_type);
    static int div(absval&, const absval&);
public:
    decimal& operator/=(const decimal&);

//
// size(), etc.
//
    bool empty() const noexcept
    {
        return val.empty();
    }
    std::size_t size() const noexcept
    {
        return val.size();
    }
    void shrink_to_fit()
    {
        val.shrink_to_fit();
    }

    std::size_t unnormalized_digits() const noexcept
    {
        return size();
    }
    std::size_t digits()
    {
        round();
        return unnormalized_digits();
    }
};

//
// Nonmember functions:
//

using std::swap;
inline void swap(decimal& lhs, decimal& rhs) noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

inline std::string to_string(const decimal& value,
                             bool scientific = false,
                             int precision = INT_MAX)
{
    return value.to_string(scientific, precision);
}

inline integer to_integer(const decimal& val, rounding r = all_to_zero)
{
    return val.to_integer(r);
}

inline decimal reciprocal(const decimal& val)
{
    decimal temp;
    temp.set_to_one();
    temp /= val;
    return temp;
}

//
// Arithmetic operators:
//

inline bool operator==(const decimal& lhs, const decimal& rhs) noexcept
{
    return lhs.compare(rhs) == 0;
}
inline bool operator!=(const decimal& lhs, const decimal& rhs) noexcept
{
    return lhs.compare(rhs) != 0;
}
inline bool operator<(const decimal& lhs, const decimal& rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}
inline bool operator>(const decimal& lhs, const decimal& rhs) noexcept
{
    return lhs.compare(rhs) > 0;
}
inline bool operator<=(const decimal& lhs, const decimal& rhs) noexcept
{
    return lhs.compare(rhs) <= 0;
}
inline bool operator>=(const decimal& lhs, const decimal& rhs) noexcept
{
    return lhs.compare(rhs) >= 0;
}

inline decimal operator+(const decimal& rhs)
{
    return rhs;
}
inline decimal operator-(const decimal& rhs)
{
    decimal temp(rhs);
    temp.negate();
    return temp;
}

inline decimal operator+(const decimal& lhs, const decimal& rhs)
{
    decimal temp(lhs);
    temp += rhs;
    return temp;
}
inline decimal operator-(const decimal& lhs, const decimal& rhs)
{
    decimal temp(lhs);
    temp -= rhs;
    return temp;
}
inline decimal operator*(const decimal& lhs, const decimal& rhs)
{
    decimal temp(lhs);
    temp *= rhs;
    return temp;
}
inline decimal operator/(const decimal& lhs, const decimal& rhs)
{
    decimal temp(lhs);
    temp /= rhs;
    return temp;
}

//
// A few <cmath>-like functions:
//

inline decimal abs(const decimal& val)
{
    decimal temp(val);
    temp.abs();
    return temp;
}

inline decimal round(const decimal& val, rounding r = tie_away_zero)
{
    decimal temp(val);
    temp.set_rounding(r);
    temp.set_user_scale(0);
    temp.round();
    return temp;
}

inline decimal ceil(const decimal& val)
{
    return round(val, all_to_pos_inf);
}

inline decimal floor(const decimal& val)
{
    return round(val, all_to_neg_inf);
}

inline decimal trunc(const decimal& val)
{
    return round(val, all_to_zero);
}

inline decimal rint(const decimal& val)
{
    return round(val, tie_to_even);
}

decimal modf(const decimal&, decimal*);

decimal remainder(const decimal&, const decimal&, rounding = tie_to_even);

inline decimal fmod(const decimal& x, const decimal& y)
{
    return remainder(x, y, all_to_zero);
}

inline decimal pow(const decimal& val, int exp)
{
    decimal temp(val);
    temp.pow(exp);
    return temp;
}

inline decimal sqr(const decimal& val)
{
    decimal temp(val);
    temp *= val;
    return temp;
}

decimal copysign(const decimal&, const decimal&);

} // namespace bignum

#ifndef DECIMAL_NO_IO_OPERATORS
  #include "decimal_io.hpp"
#endif

#endif // DECIMAL_HPP_INCLUDED
