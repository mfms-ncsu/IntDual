/// @file SparseVector.h
/// @brief A sparse vector class for vectors of type int, as
/// defined in Definitions.h.
///
/// Implemented using the STL map class.
/// @author Matt Stallmann @date 2005/08/05
/// <br>$Id: SparseVector.h 25 2012-05-28 17:34:30Z mfms $

#ifndef SPARSEVECTOR_H
#define SPARSEVECTOR_H

using namespace std;

#include<map>
#include<iostream>
#include<assert.h>
#include"Definitions.h"

/// A sparse vector whose indices are unsigned integers and whose values are
/// of type int.
class SparseVector {
  typedef map< unsigned, int, less< unsigned > > sv_map;
  typedef sv_map::const_iterator sv_const_iter;
  sv_map my_vector;
  mutable sv_const_iter my_iterator;
 public:
  SparseVector(): my_vector(), my_iterator( my_vector.begin() ) {}

  /// make the vector empty
  void clear() { my_vector.clear(); }

  /// return number of entries
  unsigned size() { return my_vector.size(); }

  /// add a new entry to the vector (when the position of the new entry is
  /// not known).
  void put( unsigned index, int value ) {
    my_vector[ index ] = value;
  }

  /// add a new entry when you know it will have greater index than the
  /// previous entries (not really needed when using a map).
  void put_at_rear( unsigned index, int value ) {
    my_vector[ index ] = value;
  }

  int get( unsigned index ) const {
    int retval;
    sv_const_iter where = my_vector.find( index );
    if( where != my_vector.end() ) {
      retval = where->second;
    }
    else {
      retval = 0;
    }
    return retval;
  }

  bool more() const { return my_iterator != my_vector.end(); }
  void start() const { my_iterator = my_vector.begin(); }
  void next() const { ++my_iterator; }
  unsigned currentIndex() const { return my_iterator->first; }
  int currentValue() const { return my_iterator->second; }
  friend ostream & operator << ( ostream & out, const SparseVector & sv ) {
    out << "<";
    for( sv.start(); sv.more(); sv.next() ) {
      out << "(" << sv.currentIndex() << "," << sv.currentValue() << ")";
    }
    out << ">";
    return out;
  }
};

#endif

// Local Variables: ***
// mode:c++ ***
// End: ***

//  [Last modified: 2012 05 28 at 17:27:58 GMT]
