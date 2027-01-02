//
// integer.cpp
//
// Bill Seymour, 2026-05-25
//
// Copyright Bill Seymour 2026.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// This translation unit defines the non-inline functions
// for the integer class defined in integer.hpp.
//
// Note that the value is stored in little-endian fashion,
// so val.front() is the least significant element
// and val.back() is the most significant.
//

#ifdef NDEBUG
  #define INTEGER_NO_IO_OPERATORS
#endif
#include "integer.hpp"

#ifndef NDEBUG
  #include <iomanip>
  namespace
  {
    using std::cerr;
    using std::flush;
    using std::endl;
    using std::hex;
    using std::dec;
    using std::left;
    using std::right;
    using std::setfill;
    using std::setw;
  }
#endif

#include <stdexcept>
#include <algorithm> // reverse

#include <cstdlib>
#include <cctype>
#include <cmath> // isfinite
#include <cfenv>
#include <cassert>

namespace
{
    using std::size_t;
    using std::move;
}

namespace bignum {

#ifndef NDEBUG
  void show_abs(const char* what, const integer::absval& val)
  {
      cerr << what << " == " << hex << setfill('0') << right;
      for (size_t idx = val.size(); idx > 0; )
      {
          cerr << setw(8) << val[--idx];
      }
      cerr << endl << dec << left;
  }
#endif

//
// The constructor helpers:
//
void integer::init(unsigned long long ull)
{
    assert(val.empty());
    // additional precondition:  neg set elsewhere
    for ( ; ull != 0; ull >>= val_bits)
    {
        val.push_back(val_type(ull & val_mask));
    }
}
void integer::init(long long sll)
{
    neg = sll < 0;
    if (neg && (sll != LLONG_MIN || LLONG_MIN == -LLONG_MAX))
    {
        sll = -sll;
    }
    init(static_cast<unsigned long long>(sll));
}
void integer::init(long double ld)
{
    assert(val.empty());

    if (!std::isfinite(ld))
    {
        throw std::invalid_argument(
            "Can't convert NaNs or infinities to integer");
    }

    ld = std::trunc(ld);

    neg = ld < 0.0;
    if (neg)
    {
        ld = -ld;
    }

    static constexpr long double factor = val_mod;

    while (ld >= 1.0)
    {
        long double newval = std::trunc(ld / factor);
        long double newelem =
          #ifdef FP_FAST_FMAL
            std::fmal(-newval, factor, ld);
          #else
            ld - newval * factor;
          #endif
        val.push_back(val_type(newelem));
        ld = newval;
    }
}
void integer::init(const char* s, int radix, const char** end)
{
    assert(val.empty());

    if (nullptr == s)
    {
        throw std::invalid_argument(
            "Can't convert null char* to unbounded integer");
    }

    if (*s == '-')
    {
        neg = true;
        ++s;
    }
    else
    {
        neg = false;
        if (*s == '+')
        {
            ++s;
        }
    }

    if (radix == 0) // infer radix from string
    {
        if (*s == '0')
        {
            ++s;
            if (*s == 'x' || *s == 'X')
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

    if (radix == 16) // It might have been 16 initially,
    {                // so we might still have a 0x.
        if (*s == '0')
        {
            ++s;
            if (*s == 'x' || *s == 'X')
            {
                ++s;
            }
        }
    }
    else if (radix != 8)
    {
        radix = 10;
    }

    while (*s == '0') // Just ignore most significant zeros.
    {
        ++s;
    }

    for ( ; *s != '\0'; ++s)
    {
        unsigned char c = *s;

        bool valid_digit =
            std::isdigit(c) && (radix != 8 || c < '8') ||
            radix == 16 && std::isxdigit(c);

        if (!valid_digit)
        {
            break; // OK, just terminate the parse.
        }

        if (std::isdigit(c))
        {
            c -= '0';
        }
        else if (std::isupper(c))
        {
            c -= 'A' - 10;
        }
        else
        {
            c -= 'a' - 10;
        }

        ext_type carry = c;
        for (val_type& v : val)
        {
            carry += ext_type(v) * radix;
            v = val_type(carry & val_mask);
            carry >>= val_bits;
        }
        if (carry != 0)
        {
            val.push_back(val_type(carry));
        }
    }

    if (end != nullptr)
    {
        *end = s;
    }

    disallow_neg_zero();
}

integer::integer(const std::string& arg, int radix, size_t* pos)
{
    if (pos == nullptr)
    {
        init(arg.c_str(), radix, nullptr);
    }
    else
    {
        const char* beg = arg.c_str();
        const char* end = nullptr;
        init(beg, radix, &end);
        *pos = static_cast<size_t>(end - beg);
    }
}

unsigned long long integer::absval_to_ull() const noexcept
{
    if (val.size() <= sizeof(unsigned long long) / sizeof(val_type))
    {
        unsigned long long v = 0;

        // NB: little-endian
        for (criter it = val.crbegin(), end = val.crend(); it != end; ++it)
        {
            v = (v << val_bits) + *it;
        }
        return v;
    }
    errno = ERANGE;
    return ULLONG_MAX;
}

long double integer::to_ld() const noexcept
{
  //
  // Microsoft compilers don't grok STDC pragmas and so will give us
  // a warning here; but that's OK because it works this way anyway.
  //
  #pragma STDC FENV_ACCESS ON

    if (val.empty())
    {
        return 0.0;
    }

    static constexpr long double factor = val_mod;

    long double retval = 0.0;

    for (criter it = val.crbegin(), end = val.crend(); it != end; ++it)
    {
        std::feclearexcept(FE_ALL_EXCEPT);
        errno = 0;
        retval =
          #ifdef FP_FAST_FMAL
            std::fmal(retval, factor, static_cast<long double>(*it));
          #else
            retval * factor + *it;
          #endif
        if (errno != 0 ||
            std::fetestexcept(FE_ALL_EXCEPT) ||
            !std::isfinite(retval))
        {
            errno = ERANGE;
            return HUGE_VALL;
        }
    }

    return neg ? -retval : retval;
}

std::string integer::to_string(int radix) const
{
    assert(val.empty() || val.back() != 0);

    std::string retval;

    if (is_zero())
    {
        retval.assign(1, '0');
    }
    else
    {
        if (radix != 8 && radix != 16)
        {
            radix = 10;
        }
        const integer divisor(radix);

        integer dividend(this->val), quot, rem;

        // the digits in reverse order:
        do {
            do_div(&quot, &rem, dividend, divisor);
            char c = rem.empty() ? '0' : char(rem.val.back() + '0');
            if (c > '9')
            {
                c += 'A' - ('9' + 1);
            }
            retval.push_back(c);
            dividend.val = move(quot.val);
        } while (!dividend.empty());

        while (!retval.empty() && '0' == retval.back())
        {
            retval.pop_back();
        }
        assert(!retval.empty());

        if (neg)
        {
            retval.push_back('-');
        }

        std::reverse(retval.begin(), retval.end());
    }

    return retval;
}

//
// Compare normalized absolute values:
//
int integer::compare(const absval& lhs, const absval& rhs) noexcept
{
    assert(lhs.empty() || lhs.back() != 0);
    assert(rhs.empty() || rhs.back() != 0);

    size_t lsize = lhs.size(), rsize = rhs.size();
    if (lsize < rsize)
    {
        return -1;
    }
    if (lsize > rsize)
    {
        return +1;
    }
    // The sizes are equal.
    for (size_t idx = lsize; idx > 0; ) // little endian
    {
        --idx;
        if (lhs[idx] < rhs[idx])
        {
            return -1;
        }
        if (lhs[idx] > rhs[idx])
        {
            return +1;
        }
    }
    return 0;
}

int integer::compare(const integer& rhs) const noexcept
{
    if (this->neg && !rhs.neg)
        return -1;
    if (!this->neg && rhs.neg)
        return +1;
    int cmp = compare(this->val, rhs.val);
    return neg && cmp != 0 ? -cmp : cmp;
}

//
// Do ++ or --:
//
void integer::do_inc_dec(bool n)
{
    if (val.empty())
    {
        set_to_one(n);
    }
    else
    {
        static const absval one(1, 1);
        if (n == neg)
        {
            add(val, one);
        }
        else
        {
            sub(val, one); // already pops leading zeros
            disallow_neg_zero();
        }
    }
}

//
// Arithmetic helpers:
//
// The additive helpers, add() and sub(), just work on absolute values;
// and we handle signs and special cases in the overloaded operators.
//
void integer::add(absval& lhs, const absval& rhs)
{
    ext_type carry = 0;

    iter  lit = lhs.begin(),  lend = lhs.end();
    citer rit = rhs.cbegin(), rend = rhs.cend();
    for ( ; lit != lend && rit != rend; ++lit, ++rit)
    {
        carry += *lit;
        carry += *rit;
        *lit = val_type(carry & val_mask);
        carry >>= val_bits;
    }
    for ( ; carry != 0 && rit != rend; ++rit)
    {
        //
        // No more lhs elements, but there are still rhs elements,
        // and there was a carry.
        //
        carry += *rit;
        lhs.push_back(val_type(carry & val_mask));
        carry >>= val_bits;
    }
    for ( ; rit != rend; ++rit)
    {
        //
        // No more carries, but still more rhs elements.
        //
        lhs.push_back(*rit);
    }
    for ( ; carry != 0 && lit != lend; ++lit)
    {
        //
        // No more rhs elements, but there are still lhs elements,
        // and there was a carry.
        //
        carry += *lit;
        *lit = val_type(carry & val_mask);
        carry >>= val_bits;
    }
    if (carry != 0)
    {
        //
        // No more elements on either side, but we still have one last carry.
        //
        lhs.push_back(val_type(carry));
    }
}
//
// Subtraction has the preconditions that the minuend be not less than
// the subtrahend, and both have been normalized.
//
void integer::sub(absval& lhs, const absval& rhs)
{
    assert(compare(lhs, rhs) >= 0);
    // and so lhs.size() >= rhs.size()

    ext_type minuend;
    val_type borrow = 0;

    iter  lit = lhs.begin(),  lend = lhs.end();
    citer rit = rhs.cbegin(), rend = rhs.cend();
    for ( ; rit != rend; ++lit, ++rit)
    {
        minuend = *lit;
        if (minuend == 0)
        {
            if (*rit != 0 || borrow != 0)
            {
                minuend = val_mod - borrow;
                borrow = 1;
            }
        }
        else
        {
            minuend -= borrow;
            if (minuend < *rit)
            {
                minuend += val_mod;
                borrow = 1;
            }
            else
            {
                borrow = 0;
            }
        }
        *lit = val_type((minuend - *rit) & val_mask);
    }

    if (borrow != 0)
    {
        assert(lit != lend);
        for ( ; lit != lend; ++lit)
        {
            if (*lit != 0)
            {
                --*lit;
                #ifndef NDEBUG
                  borrow = 0;
                #endif
                break;
            }
            // else "borrow from zero"
            *lit = val_mask;
            // and continue to borrow from next-MSD
        }
        assert(borrow == 0);
    }
    pop_leading_zeros(lhs);
}

//
// The additive arithmetic operators:
//
integer& integer::operator+=(const integer& rhs)
{
    if (rhs.is_zero())
    {
        return *this;
    }
    if (&rhs == this)
    {
        mul_part(this->val, 2U);
        return *this;
    }
    if (this->is_zero())
    {
        return *this = rhs;
    }
    if (rhs.neg == this->neg)
    {
        add(this->val, rhs.val);
        return *this;
    }

    //
    // Both are non-zero and the signs differ.  Subtract the smaller
    // from the larger and maybe change the sign.
    //
    int cmp = compare(this->val, rhs.val);
    if (0 == cmp)
    {
        this->clear();
        return *this;
    }
    if (cmp > 0)
    {
        sub(this->val, rhs.val);
        return *this;
    }
    //
    // The absolute of value of *this is less than the absolute value of rhs,
    // so subtract the absolute values of *this from rhs and change the sign.
    //
    absval temp(rhs.val);
    sub(temp, this->val);
    this->val = move(temp);
    this->neg = rhs.neg;
    return *this;
}
integer& integer::operator-=(const integer& rhs)
{
    if (rhs.is_zero())
    {
        return *this;
    }
    if (&rhs == this)
    {
        this->clear();
        return *this;
    }
    if (this->is_zero())
    {
        this->val = rhs.val;
        this->neg = !rhs.neg;
        return *this;
    }
    if (this->neg != rhs.neg)
    {
        add(this->val, rhs.val);
        return *this;
    }

    //
    // Both are non-zero and the signs are the same.  Subtract the smaller
    // from the larger and maybe change the sign.
    //
    int cmp = compare(this->val, rhs.val);
    if (0 == cmp)
    {
        this->clear();
        return *this;
    }
    if (cmp > 0)
    {
        sub(this->val, rhs.val);
        return *this;
    }
    absval temp(rhs.val);
    sub(temp, this->val);
    this->val = move(temp);
    this->neg = !this->neg;
    return *this;
}

//
// The multiplicative helpers, mul() and do_div(), work on integers,
// not just absvals, and handle signs and special cases because
// they're called from other than just the overloaded operators;
// but both have sub-helpers, mul_part() and div_part(), that
// work on just absolute values.
//
// Multiply by a single-element multiplier.
//
void integer::mul_part(absval& lhs, val_type rhs)
{
    ext_type carry = 0;

    for (iter it = lhs.begin(), end = lhs.end(); it != end; ++it)
    {
        carry += ext_type(*it) * rhs;
        *it = val_type(carry & val_mask);
        carry >>= val_bits;
    }
    if (carry != 0)
    {
        lhs.push_back(val_type(carry & val_mask));
    }
}
//
// Multiply by a multi-element multiplier.
//
void integer::mul(integer& lhs, const integer& rhs)
{
    //
    // Special cases, maybe premature optimization, but good for sanity:
    //
    if (lhs.is_zero())
    {
        return;
    }
    if (rhs.is_zero())
    {
        lhs.clear();
        return;
    }
    if (&lhs == &rhs)
    {
        if (lhs.is_one())
        {
            lhs.neg = false;
            return;
        }
        integer temp(move(lhs));
        mul(temp, rhs);
        lhs = move(temp);
        return;
    }
    if (rhs.is_one())
    {
        lhs.neg = lhs.neg != rhs.neg;
        return;
    }
    if (lhs.is_one())
    {
        lhs.val = rhs.val;
        lhs.neg = lhs.neg != rhs.neg;
        return;
    }

    //
    // If the product would fit in an unsigned long long:
    //
    if (lhs.val.size() + rhs.val.size() <= sizeof(unsigned long long))
    {
        unsigned long long multiplicand = lhs.absval_to_ull();
        lhs.neg = lhs.neg != rhs.neg;
        lhs.val.clear();
        lhs.init(multiplicand * rhs.absval_to_ull());
        return;
    }

    //
    // If we have a single-precision multiplier or multiplicand:
    //
    if (rhs.val.size() == 1)
    {
        mul_part(lhs.val, rhs.val.front());
        lhs.neg = lhs.neg != rhs.neg;
        return;
    }
    if (lhs.val.size() == 1)
    {
        absval temp(rhs.val);
        mul_part(temp, lhs.val.front());
        lhs.val = move(temp);
        lhs.neg = lhs.neg != rhs.neg;
        return;
    }

    //
    // Else we're stuck with generating partial products and summing them.
    //
    std::vector<absval> parts;

    //
    // Compute partial products for each rhs element, least significant first.
    //
    for (citer it = rhs.val.cbegin(), end = rhs.val.cend(); it != end; ++it)
    {
        static absval part;
        part = lhs.val;
        mul_part(part, *it);
        parts.push_back(part);
    }

    //
    // Sum the partial products.
    //
    lhs.clear();
    absval::size_type shift = 0;
    for (absval& part : parts)
    {
        //
        // For each partial product, "shift left" one additional val_type.
        //
        part.insert(part.begin(), shift, val_type(0));
        add(lhs.val, part);
        ++shift;
    }
    lhs.neg = lhs.neg != rhs.neg;
    lhs.normalize();
}

//
// Divide a partial dividend by a partial divisor
// doing a binary search for a trial quotient.
//
integer::ext_type integer::div_part(absval& lhs, const absval& rhs,
                                    ext_type min, ext_type max)
{
    if (max > min)
    {
        ext_type trial_quot = (max + min) / 2;
        absval prod_part(rhs);
        mul_part(prod_part, val_type(trial_quot));

        // If quot * divisor > dividend, quot needs to be smaller.
        if (compare(prod_part, lhs) > 0)
        {
            return div_part(lhs, rhs, min, trial_quot);
        }

        absval trial_rem = lhs;
        sub(trial_rem, prod_part);

        // If rem > divisor, quot needs to be bigger.
        if (compare(trial_rem, rhs) >= 0)
        {
            return div_part(lhs, rhs, trial_quot + 1, max);
        }

        // Got a quotient and a remainder.
        lhs = move(trial_rem);
        return trial_quot;
    }
    return 0;
}
//
// Divide lhs by rhs; put the quotient in *qptr and the remainder in *rptr.
//
void integer::do_div(integer* qptr, integer* rptr,
                     const integer& lhs, const integer& rhs)
{
    assert(qptr != &lhs);
    assert(qptr != &rhs);
    assert(rptr != &lhs);
    assert(rptr != &rhs);
    assert(qptr != rptr);
    // OK if &lhs == &rhs because they'll compare equal.

    if (rhs.is_zero())
    {
        throw std::domain_error("integer division by zero");
    }
    //
    // Zero divided by anything is zero with a remainder of zero.
    //
    if (lhs.is_zero())
    {
        if (qptr != nullptr)
        {
            qptr->clear();
        }
        if (rptr != nullptr)
        {
            rptr->clear();
        }
        return;
    }
    //
    // If the divisor is +/-1, the quotient is +/-lhs and the remainder is 0.
    //
    if (rhs.is_one())
    {
        if (qptr != nullptr)
        {
            qptr->val = lhs.val;
            qptr->neg = lhs.neg != rhs.neg;
        }
        if (rptr != nullptr)
        {
            rptr->clear();
        }
        return;
    }
    //
    // If abs(lhs) < abs(rhs), the quotient is 0 and the remainder is lhs.
    //
    int cmp = compare(lhs.val, rhs.val);
    if (cmp < 0)
    {
        if (qptr != nullptr)
        {
            qptr->clear();
        }
        if (rptr != nullptr)
        {
            *rptr = lhs;
        }
        return;
    }
    //
    // If they're equal, the quotient is +/-1 and the remainder is 0.
    //
    if (cmp == 0)
    {
        if (qptr != nullptr)
        {
            qptr->set_to_one(lhs.neg != rhs.neg);
        }
        if (rptr != nullptr)
        {
            rptr->clear();
        }
        return;
    }

    //
    // At this point, we know that lhs.val > rhs.val && rhs.val > 1.
    //
    // If lhs.val fits in an unsigned long long (and so rhs.val does too),
    // then we can do the division more efficiently.
    //
    if (lhs.val.size() <= sizeof(unsigned long long))
    {
        unsigned long long dividend = lhs.absval_to_ull();
        unsigned long long divisor  = rhs.absval_to_ull();

        if (qptr != nullptr)
        {
            unsigned long long quot = dividend / divisor;
            qptr->val.clear();
            if (quot != 0)
            {
                qptr->init(quot);
                qptr->neg = lhs.neg != rhs.neg;
            }
            else
            {
                qptr->neg = false;
            }
        }
        if (rptr != nullptr)
        {
            unsigned long long rem = dividend % divisor;
            rptr->val.clear();
            if (rem != 0)
            {
                rptr->init(rem);
                rptr->neg = lhs.neg;
            }
            else
            {
                rptr->neg = false;
            }
        }
        return;
    }

    //
    // If we have a single-precision divisor, then the "long division" routine
    // that we learned in primary school is reasonably quick.
    //
    if (rhs.val.size() == 1)
    {
        absval quotient(lhs.val); // starts with dividend, becomes quotient

        const ext_type divisor = ext_type(rhs.val.front());

        ext_type div_part = 0, rem_part = 0;

        for (size_t idx = quotient.size(); idx > 0; ) // NB: little endian
        {
            val_type& quot_part = quotient[--idx]; // NB: reference

            div_part  = (rem_part << val_bits) | quot_part;
            quot_part = val_type(div_part / divisor);
            rem_part  = div_part - ext_type(quot_part) * divisor;
        }

        if (qptr != nullptr)
        {
            pop_leading_zeros(quotient);
            qptr->val = move(quotient);
            qptr->neg = lhs.neg != rhs.neg;
        }
        if (rptr != nullptr)
        {
            if (rem_part == 0)
            {
                rptr->clear();
            }
            else
            {
                rptr->val.assign(1, val_type(rem_part));
                rptr->neg = lhs.neg;
            }
        }
        return;
    }

    //
    // If none of the above, we'll either count subtractions if the values
    // are reasonabley close, or do a more "interesting" long division.
    //

    #ifndef INTEGER_DIV_SUB_FACTOR
    #define INTEGER_DIV_SUB_FACTOR 10
    #endif

    absval quot(lhs.val), rem(rhs.val);
    sub(quot, rhs.val); // quot == abs(lhs) - abs(rhs)
    mul_part(rem, INTEGER_DIV_SUB_FACTOR); // a few divisors

    if (compare(quot, rem) < 0)
    {
        //
        // The difference between the absolute values
        // of lhs and rhs is less than some small number
        // of divisors, so just count subtractions.
        //
        val_type quot_temp = 0;
        rem = lhs.val; // start remainder with dividend
        while (compare(rem, rhs.val) >= 0)
        {
            ++quot_temp;
            sub(rem, rhs.val);
        }
        quot.assign(1, quot_temp);
    }
    else
    {
        //
        // We're stuck with multiple-precision "long division".
        //
        quot.clear();
        rem.clear();

        for (size_t idx = lhs.val.size(); idx > 0; )
        {
            // rem doubles as partial dividend.
            val_type next = lhs.val[--idx];
            if (!rem.empty() || next != 0)
            {
                rem.insert(rem.begin(), 1, next);
            }

            if (compare(rem, rhs.val) < 0) // Partial quotient is zero.
            {
                quot.insert(quot.begin(), 1, 0);
                continue;
            }

            ext_type quot_part = div_part(rem, rhs.val, 0, val_mod);
            if (quot_part > val_mask)
            {
                quot.insert(quot.begin(), 1, val_type(quot_part >> val_bits));
            }
            quot.insert(quot.begin(), 1, val_type(quot_part  & val_mask));
        }
    }

    if (qptr != nullptr)
    {
        pop_leading_zeros(quot);
        qptr->neg = !quot.empty() && lhs.neg != rhs.neg;
        qptr->val = move(quot);
    }
    if (rptr != nullptr)
    {
        rptr->neg = !rem.empty() && lhs.neg;
        rptr->val = move(rem);
    }
}

integer& integer::pow(int exp)
{
    if (exp < 0)
    {
        throw std::invalid_argument("Raising an integer to a negative power");
    }

    integer retval(*this);
    integer part;
    part.set_to_one();

    while (exp > 1)
    {
        if ((exp & 1) != 0)
        {
            part *= retval;
        }
        retval *= retval;
        exp >>= 1;
    }
    retval *= part;

    return *this = move(retval);
}

//
// Bitwise operations:
//
integer& integer::complement() noexcept
{
    for (val_type& v : val)
    {
        v = ~v;
    }
    normalize();
    return *this;
}
integer& integer::operator&=(const integer& rhs) noexcept
{
    if (&rhs == this)
    {
        return *this;
    }
    iter  lit = this->val.begin(), lend = this->val.end();
    citer rit = rhs.val.cbegin(),  rend = rhs.val.cend();
    for ( ; lit != lend && rit != rend; ++lit, ++rit)
    {
        *lit &= *rit;
    }
    if (lit != lend) // The rest should be 0s.
    {
        val.erase(lit, lend);
    }
    normalize(); // The loop could have given us most significant 0s.
    return *this;
}
integer& integer::operator^=(const integer& rhs)
{
    if (&rhs == this)
    {
        this->clear();
        return *this;
    }
    iter  lit = this->val.begin(), lend = this->val.end();
    citer rit = rhs.val.cbegin(),  rend = rhs.val.cend();
    for ( ; lit != lend && rit != rend; ++lit, ++rit)
    {
        *lit ^= *rit;
    }
    if (rit != rend) // Just copy the rest.
    {
        val.insert(lend, rit, rend);
    }
    else // The loop could have given us most significant 0s.
    {
        normalize();
    }
    return *this;
}
integer& integer::operator|=(const integer& rhs)
{
    if (&rhs == this)
    {
        return *this;
    }
    iter  lit = this->val.begin(), lend = this->val.end();
    citer rit = rhs.val.cbegin(),  rend = rhs.val.cend();
    for ( ; lit != lend && rit != rend; ++lit, ++rit)
    {
        *lit |= *rit;
    }
    if (rit != rend) // Just copy the rest.
    {
        val.insert(lend, rit, rend);
    }
    // No need to normalize since the loop can only add 1 bits.
    return *this;
}

//
// Shift helpers:
//
void integer::shift_left(unsigned cnt)
{
    absval::size_type whole_elems = cnt / val_bits; // Save for later.

    // Left-shift just cnt % val_bits for now:
    if ((cnt %= val_bits) != 0)
    {
        ext_type carry = 0;
        for (val_type& v : val)
        {
            carry |= ext_type(v) << cnt;
            v = val_type(carry & val_mask);
            carry >>= val_bits;
        }
        if (carry != 0)
        {
            val.push_back(val_type(carry));
        }
    }

    // Left-shift complete elements (shifts in zeros):
    val.insert(val.begin(), whole_elems, val_type(0));
}
void integer::shift_right(unsigned cnt)
{
    if (cnt >= val_bits) // Shifting out at least one whole element:
    {
        absval::size_type whole_elems = cnt / val_bits;
        if (whole_elems >= val.size())
        {
            clear(); // Shifting out at least all currents bits.
            return;
        }

        // Shift out complete elements:
        val.erase(val.begin(), val.begin() + whole_elems);

        // Bit count remaining to be shifted:
        cnt %= val_bits;
    }

    if (cnt != 0)
    {
        // Bits remaining in less significant elements:
        ext_type carry = ext_type(val[0]) >> cnt;

        // We'll be shifting more significant elements to the left
        // by the val_bits'-complement number of bits from now on:
        cnt = val_bits - cnt;

        for (size_t idx = 1, end = val.size(); idx != end; ++idx)
        {
            carry |= ext_type(val[idx]) << cnt;
            val[idx - 1] = carry & val_mask; // NB, set previous element.
            carry >>= val_bits;
        }

        // The most significant element:
        if (carry != 0)
        {
            val.back() = val_type(carry);
        }
        else // We shifted out the whole MSD.
        {
            val.pop_back();
            if (val.empty())
            {
                neg = false;
            }
        }
    }
}

//
// Shift operators:
//
integer& integer::operator<<=(int cnt)
{
    if (!is_zero())
    {
        if (cnt > 0)
        {
            shift_left(cnt);
        }
      // We probably have 2's-comp. ints, ...
      #if INT_MIN != -INT_MAX
        // but just in case ...
        else if (INT_MIN == cnt)
        {
            shift_right(unsigned(INT_MAX) + 1U);
        }
      #endif
        else if (cnt < 0)
        {
            shift_right(-cnt);
        }
    }
    return *this;
}
integer& integer::operator>>=(int cnt)
{
    if (!is_zero())
    {
        if (cnt > 0)
        {
            shift_right(cnt);
        }
      #if INT_MIN != -INT_MAX
        else if (INT_MIN == cnt)
        {
            shift_left(unsigned(INT_MAX) + 1U);
        }
      #endif
        else if (cnt < 0)
        {
            shift_left(-cnt);
        }
    }
    return *this;
}

//
// The two non-inline non-member functions:
//
integer gcd(const integer& arg1, const integer& arg2)
{
    integer a;
    if (!arg1.is_zero() || !arg2.is_zero()) // else just return 0
    {
        a.val = arg1.val; // Start with non-const abs. values.
        integer c(arg2.val);

        if (integer::compare(a.val, c.val) < 0)
        {
            a.swap(c); // All the first iteration of the loop would do,
        }              // so save one %= operation.

        //
        // After Euclid:
        //
        for (integer r; !c.is_zero(); )
        {
            r = move(a);
            r %= c;
            a = move(c);
            c = move(r);
        }
    }
    return a;
}
integer lcm(const integer& a, const integer& c)
{
    integer retval;
    if (!a.is_zero() && !c.is_zero()) // else just return 0
    {
        retval = a;
        retval /= gcd(a,c);
        retval *= c;
        retval.abs();
    }
    return retval;
}

} // namespace bignum

// End of integer.cpp
