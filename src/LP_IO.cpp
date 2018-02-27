/// @file LP_IO.cpp
/// @brief implements methods from LP_IO.h
///
/// @author Matt Stallmann
/// @date 2012/05/18
/// $Id: LP_IO.cpp 30 2012-05-30 17:07:15Z mfms $

#include <iostream>
#include <vector>
#include <map>
#include <iomanip>
#include <sstream>
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "Definitions.h"
#include "LP_IO.h"

// input string that was most recently extracted from my_input_stream
static string last_string;

// *********
// * Utility functions
// *********

ostream & operator << ( ostream & out, const tableau_vector & V ) {
  for( unsigned i = 0; i < V.size(); ++i ) {
//     if( V[ i ] != 0 ) {
//       out << "[" << i << "," << V[ i ] << "]";
    out << " " << setw(NUMBER_WIDTH) << right << V[i];
  }
  return out;
}

/// @return an integer corresponding to s
static int string_to_int( string s )
{
  int sign = 1;
  string positive_part = s;
  // deal with - sign if any
  if ( s[0] == '-' ) {
      sign = -1;
      positive_part = s.substr( 1, s.length() - 1 );
  }
  int value;
  stringstream( positive_part ) >> value;
  return sign * value;
}

/// @return true if s is a relational operator; currently unable to handle
/// strict inequalities
static bool is_relop( string s )
{
  return (
          s == "<="
          || s == ">="
          // || s == "<"
          // || s == ">"
          || s == "="
          );
}

/// @return true if there are no more constraints; this assumes that the end
/// is aither marked by 'End' or the start of variable declarations
static bool is_end( string s )
{
  return s == "end" || s == "binary" || s == "general";
}

/// @return true if s ends with a colon
static bool is_constraint_name( string s )
{
  return s[ s.length() - 1 ] == ':';
}

static string extract_constraint_name( string s )
{
  return s.substr( 0, s.length() - 1 );
}

/// @todo there are probably functions for is_var and is_int already available

/// @return true if string begins with a letter or _ and has any number of
/// letters, digits and _'s
static bool is_var( string s )
{
  if ( ! isalpha( s[0] ) && s[0] != '_' ) return false;
  for ( unsigned i = 1; i < s.length(); i++ ) {
    if ( ! isalnum( s[i] ) && s[i] != '_' ) return false;
  }
  return true;
}

/// @return true if s is an unsigned integer
static bool is_int( string s )
{
  for ( unsigned i = 0; i < s.length(); i++ ) {
    if ( ! isdigit( s[i] ) ) return false;
  }
  return true;
}

/// @return true if s is an operator (+ or -)
static bool is_op( string s ) { return s == "+" || s == "-"; }

// *********
// * Reader methods
// *********

LP_Reader::LP_Reader( istream & input_stream ):
  my_input_stream( input_stream ),
  variable_number( 0 ),
  constraint_number( 0 ),
  number_of_terms( 0 )
{}

void LP_Reader::read()
{
  /// @todo need to deal with comments (to be implemented later)

  // read comments: only allowed at the beginning for now
  my_input_stream >> last_string;
  while ( last_string == "\\" ) {
    string comment;
    getline( my_input_stream, comment );
    my_input_stream >> last_string;
  }
  // my_input_stream is now at the last token after the comments

  // keyword signaling type of objective (only minimization handled)
#ifdef DEBUG
  cout << "start: last_string = " << last_string << endl;
#endif
  assert( last_string == "Minimize" || last_string == "min" );

  constraint_number = variable_number = 0;
  create_new_constraint();

  // read objective function - goes into row 0 with 0 in the first position
  my_matrix[ 0 ][ 0 ] = 0;

  my_input_stream >> last_string;
  // objective function could have a name
  if ( is_constraint_name( last_string ) ) {
#ifdef DEBUG
    cout << "processing constraint name"
         << ", last_string = " << last_string
         << ", constraint_number = " << constraint_number
         << endl;
#endif
    constraint_names[ constraint_number ]
      = extract_constraint_name( last_string );
    my_input_stream >> last_string;
  }
  read_expression();
#ifdef DEBUG
  cout << "After objective, matrix = " << endl;
  print_matrix();
#endif    

  // check for the phrase 'st': error if not present
  assert( last_string == "st" );

  // read constraints until the end of the ILP is signaled by the keyword
  // 'End'
  // should be made more general to handle other keywords, but they may
  // violate the assumption that all vars are 0/1
  while ( true ) {
    my_input_stream >> last_string;
    
    if ( is_end( last_string ) ) break;

    constraint_number++;
    create_new_constraint();

    if ( is_constraint_name( last_string ) ) {
#ifdef DEBUG
      cout << "processing constraint name"
           << ", last_string = " << last_string
           << ", constraint_number = " << constraint_number
           << endl;
#endif
      constraint_names[ constraint_number ]
        = extract_constraint_name( last_string );
      my_input_stream >> last_string;
    }

    read_expression();

    assert( is_relop( last_string ) );
    string relop = last_string;
    /// @todo here we are assuming last_string is ">=", if it's "<=" we need
    /// to negate everything and if it's '=' we need to create two constraints

    // read the integer after the relop and put it in column 0
    my_input_stream >> last_string;
    my_matrix[ constraint_number ][ 0 ] = string_to_int( last_string );
    // convert <= to >=: use fact that x <= y is equivalent to -x >= -y
    if ( relop == "<=" ) {
      for ( unsigned i = 0; i <= variable_number; i++ ) {
        my_matrix[ constraint_number ][ i ] = -my_matrix[ constraint_number ][ i ];
      }
    }
    // if constraint involves equality, add new <= constraint
    else if ( relop == "=" ) {
      constraint_number++;
      create_new_constraint();
      for ( unsigned i = 0; i <= variable_number; i++ ) {
        my_matrix[ constraint_number ][ i ]
          = -my_matrix[ constraint_number - 1 ][ i ];
      }
    }
#ifdef DEBUG
    cout << "After constraint " << constraint_number << ", matrix = " << endl;
    print_matrix();
#endif    
  }
  make_rectangular();
}

// precondition: last_string is the first token of an expression
void LP_Reader::read_expression()
{
#ifdef DEBUG
  cout << "-> read_expression, last_string = " << last_string << endl;
#endif
  // this is implemented as a state machine; state names are obvious
  enum {
    START,
    AFTER_OP,
    AFTER_INT,
    AFTER_VAR
  } state = START;
  int sign = 1;
  int coefficient = 1;

  // in START, you can have anything
  // in AFTER_OP, you have only int or var
  // in AFTER_INT, you must have var
  // the 'drop down' feature of cases is used here to save code repetition
  // in AFTER_VAR, you must have op
  while (
         ! is_relop( last_string )
         && last_string != "st"
         ) {
#ifdef DEBUG
    cout << " before switch: last_string = " << last_string
         << ", sign = " << sign
         << ", coefficient = " << coefficient
         << ", state = " << state
         << endl;
#endif
    switch ( state ) {
    case START:
      if ( is_op( last_string ) ) {
        sign = ( last_string == "-" ) ? -1 : 1;
        state = AFTER_OP;
        break;
      }
    case AFTER_OP:
      // either there's an integer or we drop down to state where a variable
      // is expected
      if ( is_int( last_string ) ) {
        coefficient = string_to_int( last_string );
        state = AFTER_INT;
        break;
      }
    case AFTER_INT:
      if ( ! is_var( last_string ) ) {
        cout << "illegal variable: " << last_string << endl;
        abort();
      }
      coefficient = sign * coefficient;
      process_term( coefficient, last_string );
      sign = 1;
      coefficient = 1;
      state = AFTER_VAR;
      break;
    case AFTER_VAR:
      if ( is_op( last_string ) ) {
        sign = ( last_string == "-" ) ? -1 : 1;
        state = AFTER_OP;
        break;
      }
    }
    my_input_stream >> last_string;
#ifdef DEBUG
    cout << " end of loop: last_string = " << last_string
         << ", sign = " << sign
         << ", coefficient = " << coefficient
         << ", state = " << state
         << endl;
#endif
  }
  assert( state == AFTER_VAR );
}

void LP_Reader::process_term(int coefficient, string variable)
{
#ifdef DEBUG
  cout << "-> process_term, coefficient = " << coefficient
       << ", variable = " << variable
       << ", last_string = " << last_string
       << endl;
#endif
  number_of_terms++;
  map<string, unsigned int>::iterator variable_map_ptr;
  variable_map_ptr = variable_map.find( variable );
  if ( variable_map_ptr != variable_map.end() ) {
    // variable already seen
    unsigned int var_num = variable_map_ptr->second;
    my_matrix[ constraint_number ][ var_num ] = coefficient;
  }
  else {
    // new variable
    variable_number++;
    variable_map.insert( variable_map_ptr,
                         variable_map_pair( variable, variable_number ) );
    variable_names.resize( variable_number + 1 );
    variable_names[ variable_number ] = variable;
    my_matrix[ constraint_number ].resize( variable_number + 1 );
    my_matrix[ constraint_number ][ variable_number ] = coefficient;
  }
#ifdef DEBUG
  cout << "<- process_term, variable_number = " << variable_number
    //<< my_matrix[ constraint_number ]
       << ", last_string = " << last_string
       << endl;
#endif
}

void LP_Reader::create_new_constraint()
{
  my_matrix.resize( constraint_number + 1 );
  constraint_names.resize( constraint_number + 1 );
  my_matrix[ constraint_number ].resize( variable_number + 1 );
  for ( unsigned i = 0; i <= variable_number; i++ )
    my_matrix[ constraint_number ][i] = 0;
}

void LP_Reader::make_rectangular()
{
  // resize each constraint vector (including the objective) and fill the new
  // entries with 0's
  for ( unsigned int i = 0; i <= constraint_number; i++ ) {
    unsigned int original_size = my_matrix[i].size();
    my_matrix[i].resize( variable_number + 1 );
    for ( unsigned int j = original_size + 1;
          j <= variable_number; j++ ) {
      my_matrix[i][j] = 0;
    }
  }
}

unsigned int LP_Reader::number_of_variables()
{
  return variable_number;
}

unsigned int LP_Reader::number_of_constraints()
{
  return constraint_number;
}

unsigned int LP_Reader::number_of_nonzeros() {
  return number_of_terms;
}

tableau_vector LP_Reader::get_objective()
{
  return my_matrix[0];
}

tableau_vector LP_Reader::get_constraint( unsigned int i )
{
  return my_matrix[i];
}

string LP_Reader::get_constraint_name( unsigned int i )
{
  return constraint_names[i];
}

string LP_Reader::get_variable_name( unsigned int i )
{
  return variable_names[i];
}

name_vector LP_Reader::get_variable_names()
{
  return variable_names;
}

void LP_Reader::print_matrix()
{
  cout << "Constraint matrix: "
       << constraint_number << " constraints, "
       << variable_number << " variables"
       << endl;
  for ( unsigned int i = 0; i < my_matrix.size(); i++ ) {
    cout << my_matrix[i];
    cout << endl;
  }
}

// *********
// * Writer methods
// *********

LP_Writer::LP_Writer( ostream & output_stream ): my_output_stream( output_stream ) {}

void LP_Writer::write()
{
  my_output_stream << "LP_Writer not implemented" << endl;
}

void LP_Writer::put_objective( tableau_vector objective )
{
}

void LP_Writer::put_constraint( unsigned int i, tableau_vector constraint )
{
}

void LP_Writer::put_constraint_name( unsigned int i, string name )
{
}

void LP_Writer::put_variable_name( unsigned int i, string name )
{
}

//  [Last modified: 2018 02 27 at 20:05:46 GMT]
