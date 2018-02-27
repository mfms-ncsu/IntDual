/// @file options.h
/// @brief command-line options are defined here, the command line is
/// processed, and there's a function that prints a usage message
///
/// @author Matt Stallmann @date 2018/02/27

#include"options.h"
#include"CmdLine.h"
#include"Time.h"

double time_limit = 3600;
bool trace_iterations = false;
bool trace_cuts = false;
double print_frequency = 60;    // by default, print something to stderr
                                // every minute
bool show_solution = false;
string input_file_name;

const string usage_message =
  "Usage: IntDual [OPTIONS] INPUT_FILE\n"
  "where OPTIONS is a list of 0 or more of the following;\n"
  "each option has the form '-NAME=VALUE' or simply '-NAME' for booleans;\n"
  "defaults are in ()'s\n"
  "  time              in seconds (1 hour = 3600)\n"
  "  trace             iterations, cuts, all (no tracing)\n"
  "  print_freq        how many seconds between progress messages (60)\n"
  "  solution          print values of variables between BeginSolution and EndSolution\n"
  ;

bool processOptions(int argc, char * argv[]) {
  CmdLine command_line(argc, argv);
  if( command_line.numberOfFiles() != 1 ) {
    cerr << "Should have exactly one file name on the command line." << endl;
    return false;
  }
  input_file_name = command_line.getFile(1);
  string_set valid_args;
  valid_args.insert("time");
  valid_args.insert("trace");
  valid_args.insert("trace_cuts");
  valid_args.insert("print_freq");
  valid_args.insert("solution");
  if( ! command_line.flagsAreLegal(valid_args) ) {
    return false;
  }
  if( command_line.flagPresent("time") ) {
    time_limit = command_line.doubleFlag("time");
    if( time_limit <= 0 ) {
      cerr << "Bad time limit value "
           << command_line.stringFlag("time")
           << " -- should be double > 0." << endl;
      return false;
    }
    Time::setTimeLimit(time_limit);
  }
  if ( command_line.flagPresent("solution") ) show_solution = true;
  return true;
}

void printUsage() {
  cout << usage_message;
}

void printOptions() {
  cout << "Options: "
       << "time=" << time_limit
       << endl;
}

//  [Last modified: 2018 02 27 at 19:39:41 GMT]
