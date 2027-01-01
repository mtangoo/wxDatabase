//
// decimal_parse.hpp
//
// Bill Seymour, 2024-02-02
//
// Copyright Bill Seymour 2024.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// This header just declares one enum and two functions
// defined in decimal_parse.cpp.
//

#ifndef DECIMAL_PARSE_HPP_INCLUDED
#define DECIMAL_PARSE_HPP_INCLUDED

namespace bignum { namespace parser {

int parse(int, char);

enum class act { save, back, fail };
act action(int);

} } // namespace bignum::parser

#endif // DECIMAL_PARSE_HPP_INCLUDED
