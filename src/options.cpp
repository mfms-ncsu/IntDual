/// @file options.h
/// @brief command-line options are handled here and made available to the
/// rest of the program. For simplicity, this is a module, not a class.
///
/// @author Matt Stallmann @date 2012/05/28
/// <br>$Id: options.cpp 28 2012-05-29 20:29:53Z mfms $

#include<string>
#include<iostream>
#include<sstream>
#include<float.h>
#include<string.h>
#include"Definitions.h"
#include"options.h"

string input_file_name = "";
/// fifteen minutes
double time_limit = 900;
bool trace_iterations = false;
bool trace_cuts = false;
string output_form = "";
double print_frequency = DBL_MAX;
bool verify = false;
bool check_overflow = false;

bool process_command_line( int argc, char * argv[] )
{
  // no file present
  if ( argc < 2 ) return false;

  if ( argv[1][0] == '-' ) {
    cout << "File name should not begin with '-', file name = "
         << argv[1] << endl;
    return false;
  }

  input_file_name = argv[1];
//   if ( strlen( argv[1] ) > max_file_name_length ) {
//     cout << "File name is too long, limit = "
//          << max_file_name_length ", name:" << endl;
//     cout << argv[1] << endl;
//     return false;
//   }


  //  strncpy( input_file_name, argv[1], max_file_name_length );
    
  int i = 2;
  while( i < argc ) {
 
    if ( strcmp( argv[i], "-time_limit" ) == 0 ) {
      i++;
      stringstream( argv[i] ) >> time_limit;
    } 

    else if ( strcmp( argv[i], "-trace" ) == 0 ) {
      i++;
      if ( strcmp( argv[i], "iterations" ) == 0 ) {
        trace_iterations = true;
      }
      else if ( strcmp( argv[i], "cuts" ) == 0 ) {
        trace_cuts = true;
      }
      else if ( strcmp( argv[i], "all" ) == 0 ) {
        trace_iterations = true;
        trace_cuts = true;
      }
      else {
        cout << "Unrecognized trace option: " << argv[i] << endl;
      }
    } // - trace

    else if ( strcmp( argv[i], "-output" ) == 0 ) {
      i++;
      output_form = argv[i];
      if ( output_form != "sparse"
           && output_form != "dense" ) {
        cout << "Unrecognized output format " << output_form << endl;
      }
    } // -output

    else if ( strcmp( argv[i], "-print_freq" ) == 0 ) {
      i++;
      stringstream( argv[i] ) >> print_frequency;
    } 

    else if ( strcmp( argv[i], "-verify" ) == 0 ) {
      i++;
      string answer = argv[i];
      if ( answer == "yes" ) verify = true;
      else {
        cout << "-verify must be followed by 'yes', actual answer was "
             << answer << endl;
      }
    } // -verify

    else if ( strcmp( argv[i], "-check_overflow" ) == 0 ) {
      i++;
      string answer = argv[i];
      if ( answer == "yes" ) check_overflow = true;
      else {
        cout << "-check_overflow must be followed by 'yes', actual answer was "
             << answer << endl;
      }
    } // -check_overflow

    else {
      cout << "Unrecognized option " << argv[i] << endl;
      return false;
    }

    i++;
  }  // while there are still args
  return true;
}

void print_usage_message()
{
  cout << usage_message;
}

//  [Last modified: 2017 04 21 at 15:50:24 GMT]
