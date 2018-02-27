/// @file options.h
/// @brief command-line options are declared here and made available to the
/// rest of the IntDual program; also, there's a function that sets up all
/// the options and another that prints a usage message
///
/// @author Matt Stallmann @date 2018/02/27

#ifndef _OPTIONS_H
#define _OPTIONS_H

#include<string>
#include"Definitions.h"

extern string input_file_name;
extern double time_limit;       // set in options.cpp, no real need to be shared
extern bool trace_iterations;
extern bool trace_cuts;
extern double print_frequency;
extern bool show_solution;

/// reads command line, ensures that all the options are valid and that there
/// is a file name present. and sets values for the options
/// @return true if there are no errors, false otherwise
bool processOptions(int argc, char * argv[]);

/// prints a message giving information about all available options
void printUsage();

/// prints a single line showing values of all options that affect execution
void printOptions();

#endif // _OPTIONS_H

// Local Variables: ***
// mode:c++ ***
// End: ***

//  [Last modified: 2018 02 27 at 19:13:29 GMT]
