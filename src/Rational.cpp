/// @file Rational.cpp Implements the rational number type.
/// @author Matt Stallmann @date 2005/07/07
/// $Id: Rational.cpp 15 2012-05-23 20:45:36Z mfms $

#include"Rational.h"
#include<stdexcept>             // overflow_error, runtime_error

UNSIGNED_RATIONAL_TYPE Rational::max_denominator = 0;

Rational::Rational( RATIONAL_TYPE numerator,
                    RATIONAL_TYPE denominator ) {
  assert( denominator != 0 );
  my_sign = false;
  if( denominator > 0 ) {
    my_denominator = denominator;
  }
  else {
    my_denominator = -denominator;
    my_sign = ! my_sign;
  }
  if( numerator > 0 ) {
    my_numerator = numerator;
  }
  else if( numerator == 0 ) {
    my_numerator = 0;
    my_denominator = 1;
    my_sign = false;
  }
  else {
    my_numerator = -numerator;
    my_sign = ! my_sign;
  }
  reduce( my_numerator, my_denominator );
  if( my_denominator > max_denominator ) {
    max_denominator = my_denominator;
  }
}

UNSIGNED_RATIONAL_TYPE 
Rational::gcd( UNSIGNED_RATIONAL_TYPE a, UNSIGNED_RATIONAL_TYPE b ) {
#if DEBUG > 1
  cerr << "-> gcd( " << a << ", " << b << " )" << endl;
#endif    
  if( a == b ) return a;
  UNSIGNED_RATIONAL_TYPE larger = (a >= b) ? a : b;
  UNSIGNED_RATIONAL_TYPE smaller = (a >= b) ? b : a;
  assert( smaller > 0 );
  if( smaller == 1 ) return 1;
  UNSIGNED_RATIONAL_TYPE remainder = larger % smaller;
  if( remainder == 0 ) return smaller;
  return gcd( smaller, remainder );
}

void
Rational::reduce( UNSIGNED_RATIONAL_TYPE & a, UNSIGNED_RATIONAL_TYPE & b ) {
  if( a > 1 && b > 1 ) {
    UNSIGNED_RATIONAL_TYPE common_divisor
      = gcd( a, b );
    if( common_divisor > 1 ) {
      a /= common_divisor;
      b /= common_divisor;
    }
  }
}

bool
Rational::lessThan( const Rational & other ) const
#ifndef NDEBUG
  throw(runtime_error)
#endif
{
  UNSIGNED_RATIONAL_TYPE common_divisor
    = gcd( my_denominator, other.my_denominator );
#ifndef NDEBUG
  UNSIGNED_RATIONAL_TYPE numerator_limit
    = (UNSIGNED_RATIONAL_MAX / other.my_denominator) * common_divisor;
  if( my_numerator > numerator_limit ) {
    cout << "WARNING: Product too big in Rational::lessThan (1), factors are "
         << my_numerator << " "
         << (other.my_denominator / common_divisor) << endl;
    cout << " this = " << * this << ", other = " << other << endl;
    throw runtime_error("UNSIGNED_RATIONAL_TYPE product too big");
  }
#endif
  UNSIGNED_RATIONAL_TYPE my_magnitude_factor
    = my_numerator * (other.my_denominator / common_divisor);
#ifndef NDEBUG
  numerator_limit = (UNSIGNED_RATIONAL_MAX / my_denominator) * common_divisor;
  if( other.my_numerator > numerator_limit ) {
    cout << "WARNING: Product too big in Rational::lessThan (2), factors are "
         << other.my_numerator << " "
         << (my_denominator / common_divisor) << endl;
    cout << " this = " << * this << ", other = " << other << endl;
    throw runtime_error("UNSIGNED_RATIONAL_TYPE product too big");
  }
#endif
  UNSIGNED_RATIONAL_TYPE other_magnitude_factor
    = other.my_numerator * (my_denominator / common_divisor);
  bool retval = false;
  if( my_sign && ! other.my_sign ) {
    retval = true;
  }
  else {
    // either I'm non-negative or other is negative
    if( my_sign && my_magnitude_factor > other_magnitude_factor ) {
      retval = true;
    }
    else {
      // I'm definitely non-negative
      if( ! other.my_sign && my_magnitude_factor < other_magnitude_factor ) {
        retval = true;
      }
    }
  }
  return retval;
}
  
Rational
Rational::product( RATIONAL_TYPE multiplier )
#ifndef NDEBUG
  throw(runtime_error)
#endif
{
#ifdef DEBUG
  cerr << "-> Rational::product, this = " 
       << *this << ", multiplier = " << multiplier << endl;
#endif
  Rational retval( 0, 1 );
  UNSIGNED_RATIONAL_TYPE real_multiplier = 0;
  // first, make the (real) multiplier non-negative
  if( multiplier < 0 ) {
    retval.my_sign = ! my_sign;
    real_multiplier = -multiplier;
  }
  else {
    retval.my_sign = my_sign;
    real_multiplier = multiplier;
  }
  // then take reduce it with respect to the denominator
  retval.my_denominator = my_denominator;
  reduce( real_multiplier, retval.my_denominator );
#ifndef NDEBUG
  UNSIGNED_RATIONAL_TYPE numerator_limit
    = UNSIGNED_RATIONAL_MAX / real_multiplier;
  if(retval.my_numerator > numerator_limit) {
    cout << "WARNING: Product too big in Rational::product, factors are "
         << retval.my_numerator << " " << real_multiplier << endl;
    cout << " fraction = " << * this << ", multiplier = " << multiplier
         << endl;
    throw runtime_error("UNSIGNED_RATIONAL_TYPE product too big");
  }
#endif
  retval.my_numerator = real_multiplier * my_numerator;
#ifdef DEBUG
  cerr << "<- Rational::product, retval = " << retval << endl;
#endif
  return retval;
}

RATIONAL_TYPE
Rational::floor() const
#ifndef NDEBUG
  throw(runtime_error)
#endif
{
  UNSIGNED_RATIONAL_TYPE retval_magnitude = my_numerator / my_denominator;
  bool retval_sign = my_sign;
  // special case if the fraction is negative and not a whole number
  if( my_sign && my_denominator > 1 ) {
    ++retval_magnitude;
  }
#ifndef NDEBUG
  if( retval_magnitude > (UNSIGNED_RATIONAL_TYPE) RATIONAL_MAX ) {
    cout << "WARNING: Result too big in Rational::floor, magnitude = "
         << retval_magnitude << ", sign = " << retval_sign << endl;
    cout << " fraction was " << * this << endl;
    throw runtime_error("UNSIGNED_RATIONAL_TYPE product too big");
  }
#endif
  return retval_sign ? -retval_magnitude : retval_magnitude;
}

RATIONAL_TYPE
Rational::ceil() const
#ifndef NDEBUG
  throw(runtime_error)
#endif
{
  UNSIGNED_RATIONAL_TYPE retval_magnitude = my_numerator / my_denominator;
  bool retval_sign = my_sign;
  // special case if fraction is positive and not a whole number
  if( ! my_sign && my_denominator > 1 ) {
    ++retval_magnitude;
  }
#ifndef NDEBUG
  if( retval_magnitude > (UNSIGNED_RATIONAL_TYPE) RATIONAL_MAX ) {
    cout << "WARNING: Result too big in Rational::ceil, magnitude = "
         << retval_magnitude << ", sign = " << retval_sign << endl;
    cout << " fraction was " << * this << endl;
    throw runtime_error("UNSIGNED_RATIONAL_TYPE product too big");
  }
#endif
  return retval_sign ? -retval_magnitude : retval_magnitude;
}

Rational
Rational::fractionalDistance() const {
  UNSIGNED_RATIONAL_TYPE remainder = my_numerator % my_denominator;
  UNSIGNED_RATIONAL_TYPE negative_remainder = my_denominator - remainder;
  UNSIGNED_RATIONAL_TYPE numerator_distance = remainder < negative_remainder
    ? remainder : negative_remainder;
  Rational retval( 0, 1 );
  retval.my_sign = false;
  retval.my_numerator = numerator_distance;
  retval.my_denominator = my_denominator;
  reduce( retval.my_numerator, retval.my_denominator );
  return retval;
}

//  [Last modified: 2017 04 21 at 15:50:25 GMT]
