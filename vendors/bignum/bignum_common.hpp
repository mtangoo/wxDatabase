//
// bignum_common.hpp
//
// Bill Seymour, 2026-04-08
//
// Copyright Bill Seymour 2026.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// This header declares an enumeration of a subset of rounding modes
// borrowed from WG21's P1889R1 sect. 3.3; but it's unscoped putting
// the enumerators in the bignum namespace.
//
// Also defined are some additional type traits for bignums
// and templates for human-readable names of built-in types.
//
// Also declared is a function defined in bignum_common.cpp
// that throws a std::overflow_error.
//

#ifndef BIGNUM_COMMON_HPP_INCLUDED
#define BIGNUM_COMMON_HPP_INCLUDED

#include <type_traits>

namespace bignum {

enum rounding
{
    all_to_neg_inf, all_to_pos_inf,
    all_to_zero, all_away_zero,
    all_to_even, all_to_odd,
    tie_to_neg_inf, tie_to_pos_inf,
    tie_to_zero, tie_away_zero,
    tie_to_even, tie_to_odd
};

namespace traits {

template<typename T>
using is_bool = std::is_same<typename std::remove_cv<T>::type, bool>;

template<typename T> using is_flt = std::is_floating_point<T>;

template<typename T>
struct is_sgn : std::integral_constant<bool,
    std::is_signed<T>::value && !is_flt<T>::value> { };

template<typename T>
struct is_uns : std::integral_constant<bool,
    std::is_unsigned<T>::value && !is_bool<T>::value> { };

template<typename T>
struct is_int : std::integral_constant<bool,
    is_sgn<T>::value || is_uns<T>::value> { };

} // namespace traits

namespace types {

//
// Unfortunately, std::type_info::name() isn't always human-readable.
//

template<typename T> struct name
{
    static constexpr char const * const value = "unknown type";
};
template<> struct name<bool>
{
    static constexpr char const * const value = "bool";
};
template<> struct name<char>
{
    static constexpr char const * const value = "char";
};
template<> struct name<signed char>
{
    static constexpr char const * const value = "signed char";
};
template<> struct name<unsigned char>
{
    static constexpr char const * const value = "unsigned char";
};
template<> struct name<short>
{
    static constexpr char const * const value = "short";
};
template<> struct name<unsigned short>
{
    static constexpr char const * const value = "unsigned short";
};
template<> struct name<int>
{
    static constexpr char const * const value = "int";
};
template<> struct name<unsigned int>
{
    static constexpr char const * const value = "unsigned int";
};
template<> struct name<long>
{
    static constexpr char const * const value = "long";
};
template<> struct name<unsigned long>
{
    static constexpr char const * const value = "unsigned long";
};
template<> struct name<long long>
{
    static constexpr char const * const value = "long long";
};
template<> struct name<unsigned long long>
{
    static constexpr char const * const value = "unsigned long long";
};
template<> struct name<float>
{
    static constexpr char const * const value = "float";
};
template<> struct name<double>
{
    static constexpr char const * const value = "double";
};
template<> struct name<long double>
{
    static constexpr char const * const value = "long double";
};

} // namespace types

[[noreturn]] void throw_overflow(const char*, const char*);

} // namespace bignum

#endif // BIGNUM_COMMON_HPP_INCLUDED
