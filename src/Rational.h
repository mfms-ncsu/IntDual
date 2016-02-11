/// @file Rational.h
/// @brief A class for rational numbers.
///
/// Specifically designed for use with IntTableau when calculating cuts.
/// @author Matt Stallmann
/// @date 2005/03/07
/// <br>$Id: Rational.h 25 2012-05-28 17:34:30Z mfms $

#ifndef RATIONAL_H
#define RATIONAL_H

using namespace std;

#include<iostream>
#include<stdexcept>
#include<assert.h>
#include"Definitions.h"

/// rational numbers: using UNSIGNED_RATIONAL_TYPE for both numerator and
/// denominator and a separate field for the sign.
class Rational {
  /// my_sign == true iff the number is negative (< 0)
  bool my_sign;
  UNSIGNED_RATIONAL_TYPE my_numerator;
  UNSIGNED_RATIONAL_TYPE my_denominator;
public:
  /// maximum denominator seen so far (to check whether the numbers are
  /// getting too large)
  static UNSIGNED_RATIONAL_TYPE max_denominator;

  /// create a new rational (reduce to lowest terms and fix sign if needed).
  Rational( RATIONAL_TYPE numerator = 0,
            RATIONAL_TYPE denominator = 1 );

  static const Rational ONE() { return Rational( 1, 1 ); }
  static const Rational ZERO() { return Rational( 0, 1 ); }

  /// compute greatest common divisor (recursively)
  static UNSIGNED_RATIONAL_TYPE gcd( UNSIGNED_RATIONAL_TYPE a,
                                     UNSIGNED_RATIONAL_TYPE b );

  /// reduce a and b to lowest terms, i.e., divide both by their gcd
  static void reduce( UNSIGNED_RATIONAL_TYPE & a,
                      UNSIGNED_RATIONAL_TYPE & b );

  /// return true iff this rational is strictly less than other
  bool lessThan( const Rational & other ) const
#ifndef NDEBUG
    throw(runtime_error)
#endif
    ;
  
  /// return true iff this rational is equal to other
  bool equalTo( const Rational & other ) const {
    return my_sign == other.my_sign
      && my_numerator == other.my_numerator
      && my_denominator == other.my_denominator;
  }

  /// multiply this rational by the multiplier
  Rational product( RATIONAL_TYPE multiplier )
#ifndef NDEBUG
    throw(runtime_error)
#endif
    ;

  RATIONAL_TYPE floor() const
#ifndef NDEBUG
    throw(runtime_error)
#endif
    ;

  RATIONAL_TYPE ceil() const
#ifndef NDEBUG
    throw(runtime_error)
#endif
    ;

  /// distance to the closest integer
  Rational fractionalDistance() const;

  static void initMaxDenominator() {
    max_denominator = 1;
  }

  static UNSIGNED_RATIONAL_TYPE getMaxDenominator() {
    return max_denominator;
  }

  ostream & print( ostream & out ) const {
    if( my_sign ) out << "-";
    out << my_numerator << "/" << my_denominator;
    return out;
  }

  friend ostream & operator<< ( ostream & out, const Rational & r ) {
    return r.print( out );
  }
};

#endif

// Local Variables: ***
// mode:c++ ***
// End: ***

//  [Last modified: 2012 05 28 at 17:27:43 GMT]
