/// @file LP_IO.h
/// @brief input and output classes to deal with LP format (used by CPLEX);
/// assumes a minimization problem with all constraints of the form a*x >= b;
/// constraints are appropriately converted
/// @todo convert objective in case of maximization
/// Also assumes a less general LP format than the one documented: tokens
/// must be separated by white space and white space interrupts them: so
///  - '-x' is not recognized but '- x' is
///  - 'x y' is not recognized as a single variable, but 'xy' is
/// @author Matt Stallmann
/// @date 2012/05/17
/// $Id: LP_IO.h 22 2012-05-25 20:54:26Z mfms $

#ifndef _LP_IO_H
#define _LP_IO_H

#include <vector>
#include <map>
#include <iostream>
#include <sstream>
#include <assert.h>
#include "Definitions.h"

typedef pair< string, unsigned int > variable_map_pair;

ostream & operator << ( ostream & out, const tableau_vector & V );

/// Converter of input in LP format (used for CPLEX) to an internal
/// format that can be used by IntDual
class LP_Reader {

 public:
  /// sets up the stream from which to read and initializes global variables
  LP_Reader( istream & input_stream );

  /// reads the file and creates the matrix and appropriate headers; assumes
  /// all comments are at the beginning of the file
  void read();

  /// reads a sequence of variables preceded by coefficients (interpreted as 1
  /// if missing); the sequence is terminated either by the keyword "Subject
  /// To" or by a relational operator
  /// An expression has the form:
  /// [ op ] term [ op term ]*
  /// where each term is a variable or a variable preceded by an integer; all
  /// tokens are separated by white space 
  void read_expression();

  /// Looks up the variable and puts the coefficient into the tableau matrix
  /// in the appropriate row and column
  void process_term( int coefficient, string variable);

  /// ensures that all rows of the matrix have the same length
  void make_rectangular();

  /// @return the objective function; first element is 0
  tableau_vector get_objective();

  /// creates a new row for the matrix and fills it with 0's, using the current
  /// variable number to determine the length of the vector; also creates a
  /// new entry for the vector of constraint names
  void create_new_constraint();

  /// @return number of variables
  unsigned int number_of_variables();

  /// @return number of constraints
  unsigned int number_of_constraints();

  /// @return number of nonzero entries in constraint matrix
  unsigned int number_of_nonzeros();
  
  /// @return the vector for the i-th constraint
  tableau_vector get_constraint( unsigned int i );

  /// @return the name of the i-th constraint
  string get_constraint_name( unsigned int i );

  /// @return the name of the i-th variable
  string get_variable_name( unsigned int i );

  /// @return all of the variable names as a vector (no entry for 0)
  name_vector get_variable_names();

  /// prints the contents of the matrix (for debugging)
  void print_matrix();

 private:
  istream & my_input_stream;
  /// variables are numbered: number is incremented each time a new one is
  /// encountered
  unsigned int variable_number;
  /// contraints are numbered, numbers correspond to row numbers
  unsigned int constraint_number;
  /// number of terms (nonzeros) in the tableau
  unsigned int number_of_terms;
  /// this matrix includes just the numerical values of the tableau
  tableau_matrix my_matrix;
  /// vector of constraint names
  vector< string > constraint_names;
  /// vector of variable names
  vector< string > variable_names;
  /// used to check if variable with a given name already exists and map
  /// names to positions
  map< string, unsigned int, less<string> > variable_map;
};

/// Converted from an internal format constructed by calls from IntDual to
/// LP-formatted output; if a variable does not have a name, it is assigned a
/// generic name of the form _d_<i>, where <i> is an integer; if a constraint
/// does not have a name it is printed without one
class LP_Writer {
public:
  /// sets up the stream to which to write
  LP_Writer( ostream & output_stream );
  /// writes the file
  void write();
  /// puts the objective function into the matrix; first element is the
  /// right-hand side 
  void put_objective( tableau_vector objective );
  /// puts the vector for the i-th constraint into the matrix
  void put_constraint( unsigned int i, tableau_vector constraint );
  /// puts the name of the i-th constraint into the internal representation
  void put_constraint_name( unsigned int i, string name );
  /// puts the name of the i-th variable into the internal representation
  void put_variable_name( unsigned int i, string name );

private:
  ostream & my_output_stream;
  tableau_matrix my_matrix;
  /// vector of constraint names
  vector< string > constraint_names;
  /// vector of variable names
  vector< string > variable_names;
  /// used to check if variable with a given name already exists and map
};

#endif  /* ifndef _LP_IO_H */

// Local Variables: ***
// mode:c++ ***
// End: ***

//  [Last modified: 2017 04 21 at 17:08:58 GMT]
