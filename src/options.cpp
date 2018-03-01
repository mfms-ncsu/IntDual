/// @file options.h
/// @brief command-line options are defined here, the command line is
/// processed, and there's a function that prints a usage message
///
/// @author Matt Stallmann @date 2018/02/27

#include"options.h"
#include"CmdLine.h"
#include"Time.h"

double time_limit = 3600;
string weight_option = "eligible_cols";
bool increase_dual_cost = true;
int first_frequency = 0;
int trace_iterations = std::numeric_limits<int>::max();
bool trace_cuts = false;
double print_frequency = 3600;  // by default, print something to stderr
                                // every hour, i.e., never if using standard timeout
bool show_solution = false;
string input_file_name;

const string usage_message =
  "Usage: IntDual [OPTIONS] INPUT_FILE\n"
  "where OPTIONS is a list of 0 or more of the following;\n"
  "each option has the form '-NAME=VALUE' or simply '-NAME' for booleans;\n"
  "defaults are in ()'s\n"
  "  time=DOUBLE       timeout in seconds (1 hour = 3600)\n"
  "  row_weight=STRING how to choose pivot row\n"
  "                      eligible_cols (default) - minimize number of eligible columns\n"
  "                      nonzeros - minimize nonzeros\n"
  "                      weighted_nz - minimize total abs. val. of nonzeros\n"
  "                      none - treat all rows equally\n"
  "  simple_row_choice pick first eligible row (instead of increasing dual cost)\n"
  "  first_row_freq=INT how often to choose the first eligible row (default 0 means never)\n"
  "  trace=N           trace message every N iterations (no tracing)\n"
  "  trace_cuts        trace message each time there is a cut (no tracing)\n"
  "  print_freq        how many seconds between progress messages (3600)\n"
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
  valid_args.insert("row_weight");
  valid_args.insert("simple_row_choice");
  valid_args.insert("first_row_freq");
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
  if ( command_line.flagPresent("row_weight") )
    weight_option = command_line.stringFlag("row_weight");
  if ( command_line.flagPresent("simple_row_choice") )
    increase_dual_cost = false;
  if ( command_line.flagPresent("first_row_freq") )
    first_frequency = command_line.intFlag("first_row_freq");
  if ( command_line.flagPresent("print_freq") )
    print_frequency = command_line.doubleFlag("print_freq");
  if ( command_line.flagPresent("trace") )
    trace_iterations = command_line.intFlag("trace");
  if ( command_line.flagPresent("trace_cuts") ) trace_cuts = true;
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

//  [Last modified: 2018 03 01 at 22:15:41 GMT]
