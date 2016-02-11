/// @file lpx_converter.cpp
/// @brief Converts tokens that begin with operators, such as -x into two
/// separate tokes, such a '- x'; the former appear in inputs that are
/// converted unate/binate covering problems; the latter are required by
/// LP_Reader.

/// @compile g++ -Wall -o lpx_converter lpx_converter.cpp

/// @author Matt Stallmann
/// @date 2012/05/24
/// $Id: lpx_converter.cpp 18 2012-05-24 21:07:11Z mfms $

#include <iostream>
#include <string>
#include <ctype.h>

// maximum number of tokens per line
const unsigned tokens_per_line = 60;

int main()
{
  unsigned tokens_so_far = 0;
  std::string current;
  std::string previous;
  bool silent = false;
  bool first_comment = true;
  while ( std::cin >> current ) {
    // start a new line before each comment except the first
    if ( current == "\\" ) {
      if ( ! first_comment ) std::cout << std::endl;
      first_comment = false;
      std::cout << current << " ";
      continue;
    }
    // start a new line before Min and add one after
    if ( current == "Min" ) {
      std::cout << std::endl << current << std::endl;
      continue;
    }
    // convert "st" to "Subject To" on a line by itself
    if ( current == "st" ) {
      std::cout << std::endl << "Subject To" << std::endl;
      tokens_so_far = 0;
      continue;
   }
    // ignore everything starting with "Binary" or "Generals" and up to "End"
    if ( current == "Binary" || current == "Generals"
         || ( silent && current != "End" ) ) {
      silent = true;
      continue;
    }
    // insert a blank before a token if it's not the first in the line
    if ( tokens_so_far > 0 ) std::cout << " ";
    // split up operator and variable if needed
    if ( current.length() > 1
         && ( current[0] == '+' || current[0] == '-' )
         && isalpha(current[1]) ) {
      std::cout << current[0] << " " << current.substr( 1, current.length() - 1 );
      tokens_so_far++;
    }
    else std::cout << current;
    tokens_so_far++;
    // start a new line if there are too many tokens on the current one or if
    // we're at the end of a constraint
    if ( tokens_so_far > tokens_per_line
         || previous == ">=" ) {
      std::cout << std::endl;
      tokens_so_far = 0;
    }
    previous = current;
  }
  if ( tokens_so_far > 0 ) std::cout << std::endl;
  return EXIT_SUCCESS;
}

//  [Last modified: 2016 02 11 at 20:13:53 GMT]
