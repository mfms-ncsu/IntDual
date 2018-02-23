/// @file Definitions.h
/// @brief a variety of global definitions for int-dual implementation
/// @author Matt Stallmann
/// @date 2012/05/17
/// $Id: Definitions.h 33 2012-06-06 16:42:59Z mfms $

#ifndef _DEFINITIONS_H
#define _DEFINITIONS_H

#include<vector>
#include<string>
#include<sstream>
#include<iostream>
#include<iomanip>
#include<map>
#include<limits>
#include<stdexcept>

using std::cout;
using std::cerr;
using std::endl;
using std::ostream;
using std::istream;
using std::stringstream;
using std::setw;
using std::vector;
using std::pair;
using std::map;
using std::less;
using std::right;
using std::string;
using std::runtime_error;

typedef long long int RATIONAL_TYPE;
typedef unsigned long long int UNSIGNED_RATIONAL_TYPE;
const RATIONAL_TYPE RATIONAL_MAX = std::numeric_limits<long long int>::max();
const UNSIGNED_RATIONAL_TYPE UNSIGNED_RATIONAL_MAX
	 = std::numeric_limits<unsigned long long int>::max();

typedef long long int tableau_entry_type;
const tableau_entry_type TABLEAU_ENTRY_MAX
	 = std::numeric_limits<long long int>::max();
const tableau_entry_type TABLEAU_ENTRY_MIN
	= std::numeric_limits<long long int>::min();

typedef vector< tableau_entry_type > tableau_vector;

typedef tableau_vector::const_iterator const_tableau_vector_iterator;

typedef vector< tableau_vector > tableau_matrix;

typedef vector< string > name_vector;

typedef name_vector::const_iterator const_name_vector_iterator;

typedef std::map< string, tableau_entry_type > name_value_map;
typedef name_value_map::const_iterator const_name_value_iterator;

enum label_type {
  /// 0-th row or column in tableau
  COST,
  /// represents a variable in the problem
  VARIABLE,
  /// represents a constraint
  CONSTRAINT,
  /// added as a cut
  CUT,
  /// uninitialized
  ERROR 
};

/// Used to create headers for both rows (constraints) and columns
/// (variables); if no name exists the corresponding string is empty
typedef struct {
  label_type label;
  string name;
} HEADER;

/// maximum number of entries to print (during trace printing)
const unsigned PRINT_LIMIT = 20;
/// width for printing numerical values (during trace printing)
const unsigned NUMBER_WIDTH = 3;
/// width for printing header tags: the width for a variable will turn out
/// to be TAG_WIDTH-1; a space needs to be left between the name and number
/// of a variable
const unsigned TAG_WIDTH = 3;

#endif // _DEFINITIONS_H

// Local Variables: ***
// mode:c++ ***
// End: ***

//  [Last modified: 2018 02 23 at 19:00:04 GMT]
