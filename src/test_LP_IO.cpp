/// @file test_LP_IO.cpp
/// @brief simple program for testing LP_IO classes
///
/// @author Matt Stallmann
/// @date 2012/05/18
/// $Id: test_LP_IO.cpp 14 2012-05-23 20:01:23Z mfms $

#include "Definitions.h"
#include "LP_IO.h"

#include<stdlib.h>
#include<iostream>
#include<fstream>

void write_expression( tableau_vector matrix_row, name_vector variables )
{
  bool first = true;
  for ( unsigned int i = 1; i < matrix_row.size(); i++ ) {
    if ( matrix_row[i] != 0 ) {
      if ( ! first ) cout << " + ";
      else first = false;
      if ( matrix_row[i] != 1 ) cout << matrix_row[i] << " ";
      cout << variables[i];
    }
  }
}

int main( int argc, char * argv[] ) {
  ifstream in_stream( argv[ 1 ] );
  assert( in_stream );

  LP_Reader r = LP_Reader( in_stream );
  r.read();

  name_vector variables = r.get_variable_names();

  // print the objective (without ops)
  tableau_vector obj = r.get_objective();
  write_expression( obj, variables );
  cout << endl;

  // print the constraints
  for ( unsigned int k = 1; k <= r.number_of_constraints(); k++ ) {
    tableau_vector cnst = r.get_constraint( k );
    write_expression( cnst, variables );
    cout << " >= ";
    cout << cnst[0];
    cout << endl;
  }
}

//  [Last modified: 2017 04 21 at 15:50:23 GMT]
