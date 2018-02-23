/// @file IntTableau.h
/// @brief Data structure for IP tableau (sparse matrices with integer
/// entries).
/// @author Matt Stallmann
/// @date 2005/08/08
/// $Id: IntTableau.h 33 2012-06-06 16:42:59Z mfms $

// 2005/03/07 - because truncation versus rounding is system-dependent for
// double's, incoporated a Rational class

// 2005/03/19 - added the concept of choosing a row based on expect "gain",
// i.e., a small number of negative entries whose column tops are 0.

// 2005/06/21 - modified so that the "cost" of a row is defined to be
//              n * number_of_negative_entries_with_0_cost_cols
//                + number_of_negative_entries
// got rid of INT_SIMPLE directive and the gain stack.
// Idea is to subsume the greedy maximum independent set algorithm.

// 2005/06/27 - simplified the idea of row cost even further and calculated
// it on the fly while looking for the best row rather than maintaining a
// "weight" for each row (@see Tableau.h for more details).  This appears to
// increase the execution time somewhat (probably because the weight updates
// are relatively infrequent). 

#ifndef INTTABLEAU_H
#define INTTABLEAU_H

#include <vector>
#include <functional>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <exception>
#include <stdexcept>
#include <limits>
#include <assert.h>
#include "Definitions.h"
#include "Rational.h"
#include "LP_IO.h"

using std::unary_function;
using std::binary_function;

class IntTableau {

//   friend ostream & operator << ( ostream & out, const tableau_vector & V ) {
//     for( unsigned i = 0; i < V.size(); ++i ) {
//       if( V[ i ] != 0 ) {
//         out << "[" << i << "," << V[ i ] << "]";
//       }
//     }
//     return out;
//   }

 public:
  enum label_type {
    /// 0-th row or column in tableau
    COST,
    /// represents a variable in the problem
    VARIABLE,
    /// represents a constraint
    CONSTRAINT,
    /// added as a cut
    CUT,
    /// uninitialized
    ERROR 
  };

 private:
  class header_label {
    label_type my_type;
    unsigned my_number;
    string my_name;
  public:
    /// creates an uninitialized header_label
    header_label(): my_type( ERROR),
	my_number( std::numeric_limits<unsigned int>::max() ) {}
    /// creates a header of a given type
    /// @param labels of each category are numbered in order of appearance
    /// @param name the name of the variable if type is VARIABLE
    header_label( label_type type, unsigned number, string name = "" ):
      my_type( type ), my_number( number ), my_name( name ) {}
    label_type getType() const { return my_type; }
    unsigned getNumber() const { return my_number; }
    string getName() const { return my_name; }
    friend ostream & operator << ( ostream & out, const header_label & label ) {
      switch( label.my_type ) {
      case COST:
        out << setw(TAG_WIDTH) << right << " $"; break;
      case VARIABLE: {
        size_t name_width = TAG_WIDTH;
        out << setw(name_width) << right << label.my_name
            << setw(NUMBER_WIDTH) << right << label.my_number;
        break;
      }
      case CONSTRAINT:
        out << setw(TAG_WIDTH) << right << " S"; break;
      case CUT:
        out << setw(TAG_WIDTH) << right << " %"; break;
      case ERROR:
        out << setw(TAG_WIDTH) << "!!!"; break;
      }
      if ( label.my_type != VARIABLE ) 
        out << setw(NUMBER_WIDTH) << right << label.my_number;
      return out;
    }
  };

  struct matrix_row {
    header_label my_label;
    tableau_vector my_entries;
    unsigned my_sorting_key;
    matrix_row(): my_label(), my_entries(), my_sorting_key(0) {}
    matrix_row(header_label label, tableau_vector v):
      my_label(label), my_entries(v), my_sorting_key(0) {}
  };

  friend ostream & operator << (ostream & out, const matrix_row & the_row) {
    out << the_row.my_label;
    out << ": ";
    out << the_row.my_entries;
    return out;
  }

  // used for sorting rows
  friend bool operator < (const matrix_row & R1, const matrix_row & R2) {
    return R1.my_sorting_key < R2.my_sorting_key;
  }

  static tableau_entry_type absoluteValue(tableau_entry_type x) 
#if ! defined(NDEBUG) && ! defined(BIG_INT)
    throw(runtime_error)
#endif
  {
    if( x < 0 ) {
#if ! defined(NDEBUG) && ! defined(BIG_INT)
      if( x != TABLEAU_ENTRY_MIN || TABLEAU_ENTRY_MIN == -TABLEAU_ENTRY_MAX )
        return -x;
      else {
        cerr << "Trying to take absolute value of a negative number that"
          " has no positive representation." << endl;
        cerr << " Number = " << x << endl;
        throw runtime_error("Bad absolute value");
      }
#else // NDEBUG (no debug) turned on
      return -x;
#endif
    }
    // ASSERT: x >= 0
    return x;
  }

  /// A function object that allows multiplication of a vector by a scalar
  struct multiply_by:
  public unary_function< tableau_entry_type, tableau_entry_type > {
    tableau_entry_type my_multiplier;
#if ! defined(NDEBUG) && ! defined(BIG_INT)
    tableau_entry_type my_overflow_threshold;
#endif
    multiply_by( tableau_entry_type multiplier ):
      my_multiplier( multiplier )
#if ! defined(NDEBUG) && ! defined(BIG_INT)
         ,
      my_overflow_threshold( multiplier != 0 
                             ? absoluteValue(TABLEAU_ENTRY_MAX / multiplier)
                             : TABLEAU_ENTRY_MAX )
#endif
    {}
    tableau_entry_type operator() ( tableau_entry_type factor )
#if ! defined(NDEBUG) && ! defined(BIG_INT)
         throw(runtime_error)
#endif
    {
      if( factor == 0 || my_multiplier == 0 )
        return 0;
#if ! defined(NDEBUG) && ! defined(BIG_INT)
      else if( absoluteValue( factor ) <= my_overflow_threshold ) 
#endif
        return my_multiplier * factor;
#if ! defined(NDEBUG) && ! defined(BIG_INT)
      else {
        cout << "WARNING: product too big (multiply_by), my_multiplier = "
             << my_multiplier
             << ", factor = " << factor << endl;
        throw runtime_error("Product too big");
      }
#endif
    }
  };

  /// A function object that allows subtraction of one vector from another
  /// (with checking for overflow, unlike the builtin 'minus' operator)
  struct subtract_using:
  public
    binary_function<tableau_entry_type,tableau_entry_type,tableau_entry_type> {
    subtract_using() {}
    tableau_entry_type operator() (tableau_entry_type minuend,
                                   tableau_entry_type subtrahend)
#if ! defined(NDEBUG) && ! defined(BIG_INT)
         throw(runtime_error)
#endif
    {
      if( subtrahend == 0 )
        return minuend;
      else if( minuend == 0 ) 
        return -subtrahend;
      else
#if ! defined(NDEBUG) && ! defined(BIG_INT)
      if( (minuend > 0 && subtrahend > 0)
          || (minuend < 0 && subtrahend < 0) )
#endif
        return minuend - subtrahend;
#if ! defined(NDEBUG) && ! defined(BIG_INT)
      else if( (minuend > 0 && minuend <= TABLEAU_ENTRY_MAX + subtrahend)
              || (minuend < 0 && minuend >= TABLEAU_ENTRY_MIN + subtrahend) )
        return minuend - subtrahend;
      else {
        cout << "WARNING: subtraction result too big in subtract_using:"
             << endl
             << " minuend = " << minuend 
             << ", subtrahend = " << subtrahend << endl;
        throw runtime_error("Subtraction result too big");
      }
#endif
    }
  };

  /// A function object that allows assignment of 0 to all entries
  /// (different from clearing the vector)
  struct make_zero:
  public unary_function< tableau_entry_type, tableau_entry_type > {
    tableau_entry_type operator() ( tableau_entry_type whatever ) {
      return 0;
    }
  };

  /// Return max{ alpha | col - alpha * pivot_col lex(>) 0, alpha integer }.
  /// This is -Mbar of Garfinkel and Nemhauser, but more convenient than
  /// their Mbar.
  /// If the set is empty, return a value at least as large as the current
  /// maximum tableau entry (larger if possible).
  tableau_entry_type getMbar( unsigned col_index,
                              unsigned pivot_col_index ) const;
  
  /// Make a cut using h as the fraction and the given pivot row (see
  /// Garfinkel and Nemhauser, p. 170).
  tableau_vector makeCut( Rational h, const tableau_vector & pivot_row ) const
    throw(runtime_error);

  /// Return the weight of the given row; stop computing the weight if it
  /// will exceed best_weight.
  ///
  /// Return 0 if the row has no eligible columns; this signals that the
  /// primal problem is infeasible; it also means that no weights should be
  /// negative.
  ///
  /// Row weight is defined as: # of negative entries + row length (# of
  /// variables) x # of negative entries whose columns have 0's in row 0
  /// (these entries, if chosen as pivots, will fail to increase the dual
  /// cost).
  /// Finally, any row containing a large entry (about the square root of
  /// maximum entry size) is avoided if possible, i.e., given a weight of
  /// INT_MAX-1 (INT_MAX is reserved for ineligible rows).
  ///
  /// NEW (2006/09/27): strategy can be varied at run time to make choice
  /// different.
  /// @todo Come up with better implementation, better description, and
  /// reasonable justification for the proposed strategies.
  ///
  /// NEW (2006/12/29): strategy is subdivided into a cost function (the
  /// strategy string determines this) and whether or not to choose rows that
  /// increase dual cost first.
  int getRowWeight( unsigned row_index, int best_weight,
                    string strategy,
                    bool increase_cost ) const;

  tableau_vector getColVector( unsigned col_index ) const;
 
  bool lexLessThan( const tableau_vector & v_first,
                    const tableau_vector & v_second ) const;

  void addAsRow( unsigned row_index, const tableau_vector & row_vector );

  void addAsCol( unsigned col_index, const tableau_vector & col_vector );

 private:
  /// Get index of the row (with negative column 0) whose weight is lowest (0
  /// if none is found).  See getRowWeight().
  unsigned getLowestWeightRow() const;

  /// Get index of first row with negative column 0 (0 if none is found)
  unsigned getFirstRow() const;

  /// Get negative entry T_{rj} whose column vector T[j] is lexicographically
  /// minimum (or 0 if no negative entries exist);
  unsigned getBestLexCol( unsigned row_index ) const;

  /// Return the value of h that minimizes bar{M}_j/T_{rj} (see Garfinkel and
  /// Nemhauser, page 170), where r = pivot_row_index, and bar{M}_j is
  /// min{ alpha | T[j] + alpha * T[k] lex(>) 0, alpha integer } and k =
  /// pivot_col_index.
  Rational bestCutFraction( unsigned pivot_row_index,
                            unsigned pivot_col_index ) throw(runtime_error);

  /// Add a cut row based on the current pivot and return its index.
  unsigned addCut( unsigned pivot_row_index, unsigned pivot_col_index )
    throw(runtime_error);

  /// Do the row operations involved in a pivot step
  void pivot( unsigned pivot_row_index, unsigned pivot_col_index )
    throw(runtime_error);

 public:
  /// keep track of dual simplex algorithm outcome after each iteration
  enum OutcomeType {
    /// reached an optimal integer solution
    OPTIMAL,
    /// instance is not feasible
    INFEASIBLE,
    /// computation not done, dual feasibility is maintained
    DUAL_FEASIBLE
  }; // end, OutcomeType

  // IntTableau( unsigned num_rows, unsigned num_cols );
  IntTableau( LP_Reader & lp_reader );
  unsigned getNumRows() const { return my_num_rows; }
  unsigned getNumCols() const { return my_num_cols; }

  /// Do a single pivot step
  OutcomeType pivot_step() throw(runtime_error);

  void dualSimplex(int goal = std::numeric_limits<int>::max())
    throw(runtime_error);

  tableau_vector getSolution() const;
  name_value_map getVariableValues() const;
  int getSolutionValue() const;
  OutcomeType getOutcome() const { return my_outcome; }
  int getNumIterations() const { return my_num_iterations; }
  int getNumCuts() const {
    return my_num_cuts;
  }

  // printing for trace of small examples and debugging
  ostream & print( ostream & out ) const;
  ostream & debug_print( ostream & out, bool print_cols = false ) const;

 private:                       // data
  unsigned my_num_rows;
  unsigned my_num_cols;

  /// Only column headers are stored, but columns can be retrieved using
  /// getColumnVector() method.
  vector< header_label > my_col_header;

  /// Comparator for lexicographic sort;
  /// True iff column at index1 is lexicographically greater than the column at
  /// index 2.  Uses a 'functor' like the matrix operations.
  struct lexLT :
  public
    binary_function<unsigned, unsigned, bool> {
    
  lexLT(const IntTableau & t): my_tableau(t) {}
    bool operator() ( unsigned index1, unsigned index2 ) {
      return my_tableau.lexLessThan( my_tableau.getColVector(index1),
                                     my_tableau.getColVector(index2) );
    }
  private:
    const IntTableau & my_tableau;
  };

  /// Current column permutation: to keep track of lexicographic sort.
  /// my_col_permutation[i] is index of the i-th column in sorted order.
  tableau_vector my_col_permutation;
  /// my_inverse_col_permutation[i] is the position of the i-th column in the
  /// sorted order.
  tableau_vector my_inverse_col_permutation;

  /// Sort columns in lexicographically increasing order.
  void lexSortColumns();

  /// Return a vector of column indices in which the i-th element is i
  tableau_vector identity() const;

  /// Apply the given permutation to the vector and return the result.
  /// The permutation is interpreted so that permutation[i] == j means that
  /// element j of the object is moved to position i of the result.
  tableau_vector apply(const tableau_vector & object, const tableau_vector & permutation);

  /// Apply the given permutation to a vector of headers.
  /// Interpretation is the same as for tableau_vector apply().
  vector< header_label > applyPermutation(const vector< header_label > & object,
                                          const tableau_vector & permutation);
  
  vector< matrix_row > my_matrix;

  name_vector my_variable_names;

  /// simplex steps
  int my_num_iterations;
  int my_num_cuts;
  OutcomeType my_outcome;

  /// don't allow copies (copy pointers only)
  IntTableau( const IntTableau & );
  /// don't allow copies (copy pointers only)
  IntTableau & operator = ( const IntTableau & );
};

#endif

// Local Variables: ***
// mode:c++ ***
// End: ***

//  [Last modified: 2018 02 23 at 19:01:13 GMT]
