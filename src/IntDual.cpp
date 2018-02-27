/// @file testIntTableau.cpp Test program for IntTableau class
/// <code>g++ -g -Wall -O3 testIntTableau.cpp IntTableau.cpp SparseVector.cpp CNFReader.cpp</code>
/// @author Matt Stallmann, 2004/12/01
///
/// $Id: IntDual.cpp 28 2012-05-29 20:29:53Z mfms $

#include<stdlib.h>
#include<iostream>
#include<ios>
#include<fstream>
#include<limits>
#include"IntTableau.h"
#include"options.h"
#include"Time.h"
#include"CmdLine.h"

static void print_int_pair(string tag, int value) {
  cout << tag << '\t' << value << endl;
}

static void print_double_pair(string tag, double value) {
  cout << tag << '\t' << value << endl;
}

int main( int argc, char * argv[] ) {
  if ( ! processOptions( argc, argv ) ) {
    printUsage();
    return EXIT_FAILURE;
  }
  printOptions();

  std::ifstream in_stream(input_file_name.c_str());
  if ( ! in_stream ) {
    cerr << "Unable to open file " << input_file_name << " for input." << endl;
    return EXIT_FAILURE;
  }
  LP_Reader lp_reader(in_stream);
  lp_reader.read();
  IntTableau T( lp_reader );
  cerr << "Done reading" << endl;
  print_int_pair("Variables", lp_reader.number_of_variables());
  print_int_pair("Constraints", lp_reader.number_of_constraints());
  print_int_pair("Nonzeros", lp_reader.number_of_nonzeros());
#ifdef TRACE
  cout << "The tableau is:" << endl;
  T.print(cout);
#endif

  Timer timer;
  timer.start();
  T.dualSimplex( std::numeric_limits<int>::max() );
  timer.stop();
  double runtime = timer.getTotalTime();
  print_double_pair("Runtime  ", runtime);
  IntTableau::OutcomeType outcome =  T.getOutcome();
  string outcome_string
    = (outcome == IntTableau::INFEASIBLE) ? "INFEASIBLE"
    : ((outcome == IntTableau::OPTIMAL) ? "OPTIMAL" : "DUAL_FEASIBLE");
  cout << "Outcome \t" << outcome_string << endl;
  print_int_pair("Objective", T.getSolutionValue());
  print_int_pair("IntegerCuts", T.getNumCuts());
  print_int_pair("Iterations", T.getNumIterations());

  if ( show_solution ) {
    cout << "BeginSolution" << std::endl;
    name_value_map variable_values = T.getVariableValues();
    for ( const_name_value_iterator it = variable_values.cbegin();
          it != variable_values.cend(); ++it ) {
      string variable_name = (*it).first;
      tableau_entry_type variable_value = (*it).second;
      cout << variable_name << "\t" << variable_value << std::endl;
    }
    cout << "EndSolution" << std::endl;
  }
  
  return EXIT_SUCCESS;
}

//  [Last modified: 2018 02 27 at 19:36:36 GMT]
