/// @file options.h
/// @brief command-line options are handled here and made available to the
/// rest of the program. For simplicity, this is a module, not a class.
///
/// @author Matt Stallmann @date 2012/05/28
/// <br>$Id: options.h 28 2012-05-29 20:29:53Z mfms $

#ifndef _OPTIONS_H
#define _OPTIONS_H

using namespace std;

#include<string>
#include"Definitions.h"

extern string input_file_name;
extern double time_limit;
extern bool trace_iterations;
extern bool trace_cuts;
extern string output_form;
extern double print_frequency;
extern bool verify;
extern bool check_overflow;

const string usage_message =
"Usage: IntDual INPUT_FILE [ OPTIONS ]\n"
"where OPTIONS is a list of 0 or more of the following;\n"
"each option has the form '-NAME VALUE'; defaults are in ()'s\n"
"  time_limit        in seconds (15 minutes = 900)\n"
"  trace             iterations, cuts, all (no tracing)\n"
"  print_freq        how many seconds between progress messages (no messages)\n"
"  output            sparse, dense (no solution output)\n"
"  verify            yes (don't verify solution)\n"
"  check_overflow    yes (don't check for overflow when pivoting or doing cuts)\n";

/// reads command line, sets up input file name and values of options
/// @return false if any errors encountered
bool process_command_line( int argc, char * argv [] );

/// prints a usage message
void print_usage_message();

#endif // _OPTIONS_H

// Local Variables: ***
// mode:c++ ***
// End: ***

//  [Last modified: 2012 05 29 at 16:07:06 GMT]
