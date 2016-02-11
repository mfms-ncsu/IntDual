/// @file testIntTableau.cpp Test program for IntTableau class
/// <code>g++ -g -Wall -O3 testIntTableau.cpp IntTableau.cpp SparseVector.cpp CNFReader.cpp</code>
/// @author Matt Stallmann, 2004/12/01
///
/// $Id: IntDual.cpp 28 2012-05-29 20:29:53Z mfms $

using namespace std;

#include<stdlib.h>
#include<iostream>
#include<fstream>
#include"IntTableau.h"
#include"options.h"

int main( int argc, char * argv[] ) {
  if ( ! process_command_line( argc, argv ) ) {
    print_usage_message();
    return EXIT_FAILURE;
  }

  ifstream in_stream( input_file_name.c_str() );
  assert( in_stream );
  LP_Reader lp_reader( in_stream );
  lp_reader.read();
  IntTableau T( lp_reader );
#ifdef TRACE
  cout << "The tableau is:" << endl;
  T.print( cout );
#endif
#if 0
  cout << "num_entries = " << T.getNumEntries()
       << ", max_num_entries = " << T.get_max_num_entries() << endl;
#endif

  // test dual simplex algorithm (no limits)
  T.dualSimplex( INT_MAX );
  cout << "Dual simplex quit, "
       << (( T.getOutcome() == IntTableau::OPTIMAL ) ?
           "optimum found." : ( T.getOutcome() == IntTableau::INFEASIBLE ) ?
           "infeasible." : "terminated." ) << endl; 
  cout << " cost = " << T.getSolutionValue() << endl;
  cout << " solution = ";
  tableau_vector tv = T.getSolution();
  cout << "[";
  for( const_tableau_vector_iterator itr = tv.begin();
       itr != tv.end(); itr++ ) {
    cout << " " << * itr;
  }
  cout << " ]";
  cout << endl;
#if 0
  cout << " num_entries = " << T.getNumEntries()
       << ", max_num_entries = " << T.get_max_num_entries() << endl;
#endif
  cout << " num_cuts = " << T.getNumCuts()
       << ", num_iterations = " << T.getNumIterations() << endl;

  return EXIT_SUCCESS;
}

//  [Last modified: 2012 05 29 at 16:11:16 GMT]
