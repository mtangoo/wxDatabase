//
// integer.hpp
//
// Bill Seymour, 2026-06-12
//
//-----------------------------------------------------------------------------
//
// Copyright Bill Seymour 2026.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
//-----------------------------------------------------------------------------
//
// This is the header for an open-source unbounded integer implemented
// as a sign-magnitude, little-endian vector<something unsigned>.
//
// User documentation is in integer.html; non-inline functions are defined
// in integer.cpp.  See also bignum_common.hpp for some additional type traits
// in the bignum::traits namespace, human-readable type names in the
// bignum::names namespace, and a function that throws a std::overflow_error.
//
// We deliberately require no language or library features beyond C++11
// which is why we have some conditional noexcept specifications
// for the benefit of users compiling with C++17 or later.
//

#ifndef INTEGER_HPP_INCLUDED
#define INTEGER_HPP_INCLUDED

#include <string>
#include <vector>
#include <limits>
#include <utility>
#include <stdexcept>

#include <cstddef>
#include <climits>
#include <cerrno>

#include "bignum_common.hpp"

namespace bignum {

class integer final
{
    //
    // An extended type for holding carries and partial products:
    //
    using ext_type = unsigned long long;

    //
    // We want a value_type for the vector that's as big as possible,
    // but no bigger than half the extended type's size so that
    // partial products won't overflow the extended type.
    //
    #if ULLONG_MAX / ULONG_MAX > ULONG_MAX
      using val_type = unsigned long;
    #elif ULLONG_MAX / UINT_MAX > UINT_MAX
      using val_type = unsigned int;
    //
    // It's exceedingly unlikely that we'll need to go past this point;
    // but just in case...
    //
    #elif ULLONG_MAX / USHRT_MAX > USHRT_MAX
      using val_type = unsigned short;
    #elif ULLONG_MAX / UCHAR_MAX > UCHAR_MAX
      using val_type = unsigned char;
    #else
      #error Cannot find a value type for the unbounded integer.
    #endif

    static constexpr unsigned val_bits = sizeof(val_type) * CHAR_BIT;
    static constexpr ext_type val_mod  = 1ULL << val_bits;
    static constexpr ext_type val_mask = val_mod - 1;

    //
    // The absolute value:
    //
    using absval = std::vector<val_type>; // elements stored little-endian
    using iter   = absval::iterator;
    using citer  = absval::const_iterator;
    using riter  = absval::reverse_iterator;
    using criter = absval::const_reverse_iterator;

    //
    // *this is sign-magnitude:
    //
    bool neg;
    absval val;

    static void pop_leading_zeros(absval& v) noexcept
    {
        while (!v.empty() && v.back() == 0)
        {
            v.pop_back();
        }
    }
    void disallow_neg_zero() noexcept
    {
        if (val.empty())
        {
            neg = false;
        }
    }
    void normalize() noexcept
    {
        pop_leading_zeros(val);
        disallow_neg_zero();
    }

    // if not NDEBUG in integer.cpp:
    friend void show_abs(const char*, const absval&);

//
// Special member functions and swap:
//
public:
    integer() noexcept(noexcept(absval())) : neg(false) { }

    // All other special member functions default.

    void swap(integer& other) noexcept(noexcept(val.swap(other.val)))
    {
        std::swap(neg, other.neg);
        val.swap(other.val);
    }

//
// Construction from other types:
//
private:
    //
    // Construct from absolute value (used by gcd):
    //
    integer(const absval& arg) : neg(false), val(arg)  { }
    integer(absval&& arg) noexcept(noexcept(absval(std::move(arg))))
      : neg(false), val(std::move(arg)) { }
    friend integer gcd(const integer&, const integer&);

    //
    // Helpers for other ctors:
    //
    void init(long long);
    void init(unsigned long long);
    void init(long double);

public:
    template<typename T> // signed integer
    integer(T arg,
            typename std::enable_if<traits::is_sgn<T>::value,int>::type = 0)
    {
        init(static_cast<long long>(arg));
    }
    template<typename T> // unsigned except bool
    integer(T arg,
            typename std::enable_if<traits::is_uns<T>::value,int>::type = 0)
      : neg(false)
    {
        init(static_cast<unsigned long long>(arg));
    }
    template<typename T> // is_uns<> excludes bool, so ...
    integer(T arg,
            typename std::enable_if<traits::is_bool<T>::value,int>::type = 0)
      : neg(false)
    {
        if (arg)
        {
            val.assign(1, 1);
        }
    }
    template<typename T> // traits::is_flt<> is just std::is_floating_point<>
    integer(T arg,
            typename std::enable_if<traits::is_flt<T>::value,int>::type = 0)
    {
        init(static_cast<long double>(arg));
    }

private:
    void init(const char*, int, const char**);
public:
    explicit integer(const char* arg,
                     int radix = 10,
                     const char** end = nullptr)
    {
        init(arg, radix, end);
    }
    explicit integer(const std::string&, int = 10, std::size_t* = nullptr);

//
// Assignment from other types:
//
    template<typename T>
    typename std::enable_if<std::is_arithmetic<T>::value,integer>::type&
      operator=(T rhs)
    {
        return *this = integer(rhs);
    }
    integer& assign(const char* arg, int radix = 10, const char** end = nullptr)
    {
        return *this = integer(arg, radix, end);
    }
    integer& assign(const std::string& arg,
                    int radix = 10,
                    std::size_t* pos = nullptr)
    {
        return *this = integer(arg, radix, pos);
    }

//
// Observers:
//
    bool is_zero() const noexcept
    {
        return val.empty();
    }
    bool is_odd() const noexcept
    {
        return !val.empty() && (val.front() & 1) != 0;
    }
    bool is_even() const noexcept
    {
        return !is_odd();
    }
    bool is_neg() const noexcept
    {
        return neg;
    }
    bool is_pos() const noexcept
    {
        return !is_neg() && !is_zero();
    }
    bool is_one() const noexcept
    {
        return val.size() == 1 && val.front() == 1;
    }
    bool is_one(bool n) const noexcept
    {
        return neg == n && is_one();
    }

private:
    static int compare(const absval&, const absval&) noexcept;
public:
    int compare(const integer&) const noexcept;

    int signum() const noexcept
    {
        return neg ? -1 : is_zero() ? 0 : +1;
    }

//
// Conversions to other types:
//
    explicit operator bool() const noexcept
    {
        return !is_zero();
    }
    unsigned long long absval_to_ull() const noexcept;
    long double to_ld() const noexcept;
    std::string to_string(int = 10) const;

private:
    template<typename T> T to_number(
      typename std::enable_if<traits::is_uns<T>::value,int>::type = 0) const
    {
        if (!neg)
        {
            errno = 0;
            unsigned long long temp = absval_to_ull();
            if (errno == 0 && temp <= std::numeric_limits<T>::max())
            {
                return static_cast<T>(temp);
            }
        }
        // Don't try to modwrap like built-in 2's-comp. types.
        throw_overflow("integer", types::name<T>::value);
    }

    template<typename T> T to_number(
      typename std::enable_if<traits::is_sgn<T>::value,int>::type = 0) const
    {
        errno = 0;
        unsigned long long uval = absval_to_ull();
        if (errno == 0)
        {
            if (!neg && uval <=
                static_cast<unsigned long long>(std::numeric_limits<T>::max()))
            {
                return static_cast<T>(uval);
            }
            if (neg && (uval <= LLONG_MAX ||
                        LLONG_MIN != -LLONG_MAX && // 2's-comp. min
                        LLONG_MIN == static_cast<long long>(uval)))
            {
                long long sval = uval <= LLONG_MAX ?
                                 -static_cast<long long>(uval) : LLONG_MIN;
                if (sval >= std::numeric_limits<T>::min())
                {
                    return static_cast<T>(sval);
                }
            }
        }
        throw_overflow("integer", types::name<T>::value);
    }

    template<typename T> T to_number(
      typename std::enable_if<traits::is_flt<T>::value,int>::type = 0) const
    {
        errno = 0;
        long double temp = to_ld();
        if (errno == 0 &&
            temp <= std::numeric_limits<T>::max() &&
            temp >= std::numeric_limits<T>::min())
        {
            return static_cast<T>(temp);
        }
        throw_overflow("integer", types::name<T>::value);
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
    void clear() noexcept
    {
        neg = false;
        val.clear();
    }
    integer& set_to_zero() noexcept
    {
        clear();
        return *this;
    }
    integer& set_to_one(bool n = false)
    {
        neg = n;
        val.assign(1, 1);
        return *this;
    }
    integer& negate() noexcept
    {
        if (!is_zero())
        {
            neg = !neg;
        }
        return *this;
    }
    integer& abs() noexcept
    {
        neg = false;
        return *this;
    }

//
// Arithmetic operations:
//

private:
    void do_inc_dec(bool);
public:
    integer& operator++()
    {
        do_inc_dec(false);
        return *this;
    }
    integer& operator--()
    {
        do_inc_dec(true);
        return *this;
    }

    integer operator++(int)
    {
        integer temp(*this);
        do_inc_dec(false);
        return temp;
    }
    integer operator--(int)
    {
        integer temp(*this);
        do_inc_dec(true);
        return temp;
    }

private:
    static void add(absval&, const absval&);
    static void sub(absval&, const absval&);
public:
    integer& operator+=(const integer&);
    integer& operator-=(const integer&);

private:
    static void mul_part(absval&, val_type);
    static void mul(integer&, const integer&);
public:
    integer& operator*=(const integer& rhs)
    {
        mul(*this, rhs);
        return *this;
    }

private:
    static ext_type div_part(absval&, const absval&, ext_type, ext_type);
    static void do_div(integer*, integer*, const integer&, const integer&);
public:
    integer& operator/=(const integer& rhs)
    {
        integer temp;
        do_div(&temp, nullptr, *this, rhs);
        return *this = std::move(temp);
    }
    integer& operator%=(const integer& rhs)
    {
        integer temp;
        do_div(nullptr, &temp, *this, rhs);
        return *this = std::move(temp);
    }

    integer& pow(int);
    integer& sqr()
    {
        integer temp(*this);
        return *this *= temp;
    }

    struct div_t;
    div_t div(const integer&) const;

//
// Bitwise operations:
//
    integer& complement() noexcept;
    integer& operator&=(const integer&) noexcept;
    integer& operator^=(const integer&);
    integer& operator|=(const integer&);
private:
    void shift_left(unsigned);
    void shift_right(unsigned);
public:
    integer& operator<<=(int);
    integer& operator>>=(int);

//
// Size, etc.:
//
    bool empty() const noexcept
    {
        return val.empty();
    }
    std::size_t elem_size() const noexcept
    {
        return sizeof(val_type);
    }
    std::size_t size() const noexcept
    {
        return val.size() * sizeof(val_type);
    }
    std::size_t capacity() const noexcept
    {
        return val.capacity() * sizeof(val_type);
    }
    void shrink_to_fit()
    {
        val.shrink_to_fit();
    }
};

struct integer::div_t final
{
    integer quot, rem;
    // All special member functions default.
    void swap(div_t& other) noexcept(noexcept(rem.swap(other.rem)))
    {
        quot.swap(other.quot);
        rem.swap(other.rem);
    }
};
inline integer::div_t integer::div(const integer& divisor) const
{
    div_t retval;
    do_div(&retval.quot, &retval.rem, *this, divisor);
    return retval;
}
inline integer::div_t div(const integer& dividend, const integer& divisor)
{
    return dividend.div(divisor);
}

//
// Miscellaneous non-member functions:
//

using std::swap;
inline void swap(integer& lhs, integer& rhs) noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
inline void swap(integer::div_t& lhs, integer::div_t& rhs)
  noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

inline integer abs(const integer& val)
{
    integer temp(val);
    temp.abs();
    return temp;
}

inline std::string to_string(const integer& val, int radix = 10)
{
    return val.to_string(radix);
}

integer gcd(const integer&, const integer&);
integer lcm(const integer&, const integer&);

//
// Comparisons:
//
inline bool operator==(const integer& lhs, const integer& rhs) noexcept
{
    return lhs.compare(rhs) == 0;
}
inline bool operator!=(const integer& lhs, const integer& rhs) noexcept
{
    return lhs.compare(rhs) != 0;
}
inline bool operator<(const integer& lhs, const integer& rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}
inline bool operator>(const integer& lhs, const integer& rhs) noexcept
{
    return lhs.compare(rhs) > 0;
}
inline bool operator<=(const integer& lhs, const integer& rhs) noexcept
{
    return lhs.compare(rhs) <= 0;
}
inline bool operator>=(const integer& lhs, const integer& rhs) noexcept
{
    return lhs.compare(rhs) >= 0;
}

//
// Arithmetic operations:
//

inline integer operator+(const integer& rhs)
{
    return rhs;
}
inline integer operator-(const integer& rhs)
{
    integer temp(rhs);
    temp.negate();
    return temp;
}

inline integer operator+(const integer& lhs, const integer& rhs)
{
    integer temp(lhs);
    temp += rhs;
    return temp;
}
inline integer operator-(const integer& lhs, const integer& rhs)
{
    integer temp(lhs);
    temp -= rhs;
    return temp;
}
inline integer operator*(const integer& lhs, const integer& rhs)
{
    integer temp(lhs);
    temp *= rhs;
    return temp;
}
inline integer operator/(const integer& lhs, const integer& rhs)
{
    integer temp(lhs);
    temp /= rhs;
    return temp;
}
inline integer operator%(const integer& lhs, const integer& rhs)
{
    integer temp(lhs);
    temp %= rhs;
    return temp;
}

inline integer pow(const integer& arg, int exp)
{
    integer temp(arg);
    temp.pow(exp);
    return temp;
}
inline integer sqr(const integer& arg)
{
    integer temp(arg);
    temp *= arg;
    return temp;
}

//
// Bitwise operations:
//

inline integer operator~(const integer& rhs)
{
    integer temp(rhs);
    temp.complement();
    return temp;
}
inline integer operator&(const integer& lhs, const integer& rhs)
{
    integer temp(lhs);
    temp &= rhs;
    return temp;
}
inline integer operator^(const integer& lhs, const integer& rhs)
{
    integer temp(lhs);
    temp ^= rhs;
    return temp;
}
inline integer operator|(const integer& lhs, const integer& rhs)
{
    integer temp(lhs);
    temp |= rhs;
    return temp;
}
inline integer operator<<(const integer& lhs, int rhs)
{
    integer temp(lhs);
    temp <<= rhs;
    return temp;
}
inline integer operator>>(const integer& lhs, int rhs)
{
    integer temp(lhs);
    temp >>= rhs;
    return temp;
}

} // namespace bignum

#ifndef INTEGER_NO_IO_OPERATORS
  #include "integer_io.hpp"
#endif

#endif // INTEGER_HPP_INCLUDED
