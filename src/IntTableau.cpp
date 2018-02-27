/// @file IntTableau.cpp
/// @brief Implementation of data structure for IP tableaux, using vectors.
/// @author Matt Stallmann
/// @date 2005/08/08
/// $Id: IntTableau.cpp 33 2012-06-06 16:42:59Z mfms $

#include<iostream>
#include<iomanip>
#include<stdexcept>             // overflow_error
#include<algorithm>             // for sorting
#include<assert.h>
#include<limits>
#include"Time.h"
#include"IntTableau.h"
#include"options.h"

using std::negate;
using std::setfill;
using std::left;

/// @todo Need to figure out how to handle all the #ifdef UMBRA code since
/// much of it is used to define options, get statistics, and keep track of
/// runtime

/// @todo Would be nice to have a way to output intermediate tableaux, both
/// for interrupting and continuing and for displaying the structure of
/// nonzero elements.

/// @todo Should report iterations and iterations without improvement (at
/// least), perhaps other data, when the dual simplex exits because of
/// overflow.

tableau_entry_type
IntTableau::getMbar( unsigned col_index,
                     unsigned pivot_col_index ) const {
  // assume both vectors are lexicographically positive
  // and pivot_col_vector lex(<) this vector
#ifdef TRACE_CUTS
  cout << "-> IntTableau::getMbar( " << col_index
       << ", " << pivot_col_index << " )" << endl;
#endif
  tableau_entry_type alpha = TABLEAU_ENTRY_MAX;
  unsigned row_index = 0;
  for( ; row_index <= my_num_rows; ++row_index ) {
    // ensure that pivot_col is lex min
    assert( my_matrix[ row_index ].my_entries[ col_index ]
            >= my_matrix[ row_index ].my_entries[ pivot_col_index ] );
    if( my_matrix[ row_index ].my_entries[ col_index ] > 0
        && my_matrix[ row_index ].my_entries[ pivot_col_index ] <= 0 ) {
      break;                    // Mbar can be as large as it wants
    }
    if( my_matrix[ row_index ].my_entries[ pivot_col_index ] > 0 ) {
      alpha = my_matrix[ row_index ].my_entries[ col_index ]
        / my_matrix[ row_index ].my_entries[ pivot_col_index ];
      break;
    }
  } // end, look for first place where one of the two columns has a positive
    // entry.
#ifdef TRACE_CUTS
  cout << " first alpha found, row = " << row_index
       << ", alpha = " << alpha << endl;
#endif
  // any entry bigger than this should not be multiplied by alpha
  tableau_entry_type entry_limit = TABLEAU_ENTRY_MAX / alpha;
  
  // At this point, there are three possibilities:
  //  (a) my_matrix[ row_index ].my_entries[ col_index ]
  //      - alpha * my_matrix[ row_index ].my_entries[ pivot_col_index ] > 0,
  //      which means we're ok (the column vector remains lexicographically
  //      positive if alpha * pivot_col is subtracted)
  //  (b) the rest of this column > alpha * the rest of pivot column
  //      vector, which means we can let the entry at this row go to 0,
  //  (c) or not, which means we need to leave a value of at least 1 in
  //      this position.
  if( my_matrix[ row_index ].my_entries[ pivot_col_index ] > entry_limit ) {
    cout << "WARNING: Product too big in IntTableau::getMbar (1), alpha = "
         << alpha << ", entry = " << my_matrix[ row_index ].my_entries[ pivot_col_index ]
         << endl;
    throw runtime_error("Product too big");
  }
  if( my_matrix[ row_index ].my_entries[ col_index ]
      == alpha * my_matrix[ row_index ].my_entries[ pivot_col_index ] ) {
    // case (b) or (c) above; in case (a) nothing needs to be done
    bool done = false;          // true if we found a spot where the two
                                // vectors are unequal
    for( ; row_index <= my_num_rows && ! done; ++row_index ) {
      if( my_matrix[ row_index ].my_entries[ pivot_col_index ] > entry_limit ) {
        cout << "WARNING: Product too big in IntTableau::getMbar (2), alpha = "
             << alpha << ", entry = "
             << my_matrix[ row_index ].my_entries[ pivot_col_index ] << endl;
        throw runtime_error("Product too big");
      }
      if( my_matrix[ row_index ].my_entries[ col_index ]
          > alpha * my_matrix[ row_index ].my_entries[ pivot_col_index ] ) {
        done = true;            // case (b), we're cool
      }
      else if( my_matrix[ row_index ].my_entries[ col_index ]
               < alpha * my_matrix[ row_index ].my_entries[ pivot_col_index ] ) {
        --alpha;                // case (c), alpha needs to be reduced by 1
        done = true;
      }
    }
    // if the column and alpha * pivot column were equal, also need to
    // decrease alpha (unless alpha == 1, which means there's a linear
    // dependence and the other column can go away)
    if( ! done && alpha != 1 ) {
      --alpha;
    }
  }
#ifdef TRACE_CUTS
  cout << "<- IntTableau::getMbar( " << col_index
       << ", " << pivot_col_index << " )"
       << ", Mbar = " << alpha << endl;
#endif  
  return alpha;
} // end, getMbar

tableau_vector
IntTableau::makeCut( Rational h, const tableau_vector & pivot_row ) const
  throw(runtime_error) {
#ifdef DEBUG
  cout << "-> tableau_vector::makeCut( " << h << " ), V = "
       << pivot_row << endl;
#endif
#if defined(UMBRA)
  statisticPtrForAlgorithm->get("SimplexCuts")->incr();
#endif
  tableau_vector retval = pivot_row;
  // could do something fancy with a function object here, but I'm sticking
  // to the original algorithm (except for the sparsity issue).
  for( unsigned j = 0; j <= my_num_cols; ++j ) {
    tableau_entry_type value = retval[ j ];
    if( value != 0 ) {
      RATIONAL_TYPE new_value = h.product( value ).floor();
#if TABLEAU_ENTRY_MAX < RATIONAL_MAX
      if( new_value > TABLEAU_ENTRY_MAX ) {
        cerr << "Number too big in IntTableau::makeCut, new_value = "
             << new_value << ", original = " << value << endl;
        throw runtime_error("Number too big");
      }
#endif // block of code needed only when tableau_entry_type has less precision
       // than RATIONAL_TYPE
      retval[ j ] = new_value;
    }
  }
#ifdef DEBUG
  cout << "<- tableau_vector::makeCut, retval = " << retval << endl;
#endif
  return retval;
} // end, makeCut()

int
IntTableau::getRowWeight(unsigned row_index, int best_weight,
                         string strategy, bool increase_cost) const {
#ifdef DEBUG_RW
  cout << "-> IntTableau::getRowWeight" << endl;
  cout << " this row = " << my_matrix[ row_index ] << endl;
  cout << " best = " << best_weight
       << " strategy = " << strategy
       << " increase_cost = " << increase_cost
       << endl;
#endif
  int row_weight = 0;

  // true iff there was at least one eligible column in this row; otherwise
  // the primal problem is infeasible and this row should be chosen
  bool eligible_column_found = false;

  // true iff an eligible column that does not increase cost has been found.
  bool nonincreasing_column = false;

  // increase weight by this much if there is an eligible column with no cost
  // increase
  const int WEIGHT_INCREASE = std::numeric_limits<int>::max() / 2;

  /// @todo fix this rather awkward implementation with lots of code
  /// repetition.

  if( strategy == "eligible_cols" ) {
    // weight = # of eligible columns
    // eligible column that yields no dual cost increase) a large number
    for( unsigned j = 1; j <= my_num_cols; ++j ) {
      if( my_matrix[row_index].my_entries[j] < 0 ) {
        eligible_column_found = true;
        row_weight++;
        if( my_matrix[0].my_entries[j] == 0 ) nonincreasing_column = true;
        if( row_weight >= best_weight ) {
          eligible_column_found = true; // just to be safe
          break;
        }
      }
    } // end, for all entries of this row
  } // end, eligible_cols

  else if( strategy == "nonzeros" ) {
    for( unsigned j = 1; j <= my_num_cols; ++j ) {
      if( my_matrix[ row_index ].my_entries[ j ] != 0 ) {
        ++row_weight;
        if( my_matrix[row_index].my_entries[j] < 0) {
          eligible_column_found = true;
          if( my_matrix[0].my_entries[j] == 0 ) nonincreasing_column = true;
        }
        if( row_weight >= best_weight ) {
          eligible_column_found = true; // just to be safe
          break;
        }
      }
    } // end, for all entries of this row
  } // end, nonzeros

  else if( strategy == "weighted_nz" ) { 
    // add absolute values of nonzeros
    for( unsigned j = 1; j <= my_num_cols; ++j ) {
      if( my_matrix[row_index].my_entries[j] != 0 ) { 
        if( my_matrix[row_index].my_entries[j] < 0) {
          eligible_column_found = true;
          if( my_matrix[0].my_entries[j] == 0 ) nonincreasing_column = true;
        }
        row_weight += absoluteValue(my_matrix[row_index].my_entries[j]);
        if( row_weight >= best_weight ) {
          eligible_column_found = true; // just to be safe
          break;
        }
      }
    } // end, for all entries of this row
  } // end, weighted_nz

  else if( strategy == "none" ) {
    for( unsigned j = 1; j <= my_num_cols; ++j ) {
      if( my_matrix[row_index].my_entries[j] < 0) {
        eligible_column_found = true;
        if( my_matrix[0].my_entries[j] == 0 ) nonincreasing_column = true;
      }
    } // end, for all entries of this row
  } // end, none

  else {
    cerr << "Unknown row weight strategy " << strategy << endl;
    abort();
  }

  // no eligible entries found; choose this row because it proves the primal
  // problem infeasible.
  if( ! eligible_column_found ) {
    row_weight = 0;
  }
  // bump weight of this row if dual cost increase is a concern and there's
  // an eligible column that fails to increase
  else if( increase_cost && nonincreasing_column
           && row_weight < best_weight ) {
    row_weight += WEIGHT_INCREASE;
  }
  if( row_weight < 0 ) {
    // overflow occurred
    row_weight = std::numeric_limits<int>::max() - 1;
  }
#ifdef DEBUG_RW
  cout << "<- IntTableau::getRowWeight, row_weight = " << row_weight
       << endl;
#endif
  return row_weight;
}

bool
IntTableau::lexLessThan( const tableau_vector & v_first,
                         const tableau_vector & v_second ) const {
  bool retval = false;
  for( const_tableau_vector_iterator itr_first = v_first.begin(),
         itr_second = v_second.begin();
       itr_first != v_first.end() && itr_second != v_second.end();
       ++itr_first, ++itr_second ) {
    if( * itr_first < * itr_second ) {
      retval = true;
      break;
    }
    else if( * itr_first > * itr_second ) {
      break;
    }
  }
  return retval;
}

void
IntTableau::lexSortColumns() {
  /// @todo It might be more efficient if we stored tableaux by columns.
  my_col_permutation = identity();
  tableau_vector::iterator first_real_col = my_col_permutation.begin();
  ++first_real_col;

  // Sort the permutation starting at index 1 using lexGreaterThan
  lexLT lexCmp(*this);
  sort(first_real_col, my_col_permutation.end(), lexCmp);
  
  // create the inverse permutation for later use
  for( unsigned i = 1; i <= my_num_cols; ++i ) {
    my_inverse_col_permutation[my_col_permutation[i]] = i;
  }
#ifdef DEBUG_SORT
  cout << "Matrix is:" << endl;
  print(cout);
  cout << "After column sort, permutation is:" << endl;
  cout << my_col_permutation << endl;
  cout << "Inverse permutation is:" << endl;
  cout << my_inverse_col_permutation << endl;
#endif
}

IntTableau::IntTableau( LP_Reader & lp_reader ):
  my_num_rows( lp_reader.number_of_constraints() ),
  my_num_cols( lp_reader.number_of_variables() ),
  my_col_header(),
  my_col_permutation( lp_reader.number_of_variables() + 1 ),
  my_inverse_col_permutation( lp_reader.number_of_variables() + 1 ),
  my_matrix(),
  my_num_iterations( 0 ),
  my_num_cuts( 0 ),
  my_outcome( DUAL_FEASIBLE )
{
  my_col_header.resize( my_num_cols + 1 );
  my_matrix.resize( my_num_rows + 1 );
  my_variable_names = lp_reader.get_variable_names();

  // setting up column headers: column 0 represents dual costs, the rest of
  // row 0 represents variables
  my_col_header[ 0 ] = header_label( COST, 0 );
  for( unsigned j = 1; j <= my_num_cols; ++j ) {
    my_col_header[ j ] = header_label( VARIABLE, j, my_variable_names[j] );
  }
  
  // row 0 represents the weights
  my_matrix[ 0 ].my_label = header_label( COST, 0 );
  my_matrix[ 0 ].my_entries.resize( my_num_cols + 1, 0 );
  tableau_vector objective = lp_reader.get_objective();
  unsigned int position = 0;
  for( const_tableau_vector_iterator itr = objective.begin();
       itr != objective.end(); itr++ ) {
    my_matrix[ 0 ].my_entries[ position ]
      = * itr;
    position++;
  }

#ifdef DEBUG
  cout << "Objective set up properly, objective = " << my_matrix[ 0 ] << endl; 
  cout << " num_vars = " << lp_reader.number_of_variables()
       << " num_const = " << lp_reader.number_of_constraints()
       << endl;
#endif
  // need to ensure that all columns are lexicographically positive, so we
  // add a constraint of the form sum(all variables) <= INT_MAX;
  // this becomes the new constraint 1; has to be first to ensure
  // lexicographically positive
  my_num_rows++;
  my_matrix.resize( my_num_rows + 1 );
  my_matrix[ 1 ].my_label
    = header_label( CONSTRAINT, 1 );
  my_matrix[ 1 ].my_entries.resize( my_num_cols + 1, 0 );
  my_matrix[ 1 ].my_entries[ 0 ] = std::numeric_limits<int>::max();
  for( unsigned j = 1; j <= my_num_cols; ++j ) {
    my_matrix[ 1 ].my_entries[ j ] = 1;
  }

  // now the rows representing the original constraints; for a dual tableau,
  // the entries are negated
  for ( unsigned int original_constraint_number = 1;
        original_constraint_number <= lp_reader.number_of_constraints();
        original_constraint_number++ ) {
    unsigned int tableau_constraint_number = original_constraint_number + 1;
    tableau_vector constraint
      = lp_reader.get_constraint( original_constraint_number );
    my_matrix[ tableau_constraint_number ].my_label
      = header_label( CONSTRAINT, tableau_constraint_number );
    my_matrix[ tableau_constraint_number ].my_entries
      .resize( my_num_cols + 1, 0 );
    for( unsigned int i = 0; i < constraint.size(); i++ ) {
      my_matrix[ tableau_constraint_number ].my_entries[i]
        = -constraint[i];
    }
  }
#ifdef DEBUG
  cout << "After reading matrix:" << endl;
  debug_print( cout );
#endif
} // end, IntTableau( LP_Reader )

tableau_vector IntTableau::getColVector( unsigned col_index ) const {
  tableau_vector retval( my_num_rows + 1, 0 );
  for( unsigned i = 0; i <= my_num_rows; ++i ) {
    retval[ i ] = my_matrix[ i ].my_entries[ col_index ];
  }
  return retval;
}

tableau_vector IntTableau::identity() const {
  tableau_vector retval( my_num_cols + 1, 0 );
  for( unsigned i = 0; i <= my_num_cols; ++i ) {
    retval[i] = i;
  }
  return retval;
}

tableau_vector
IntTableau::apply(const tableau_vector & object, const tableau_vector & permutation) {
  tableau_vector retval( object.size(), 0 );
  for( unsigned i = 0; i < object.size(); ++i ) {
    retval[i] = object[permutation[i]];
  }
  return retval;
}

vector< IntTableau::header_label >
IntTableau::applyPermutation(const vector< header_label > & object,
                             const tableau_vector & permutation) {
  vector< header_label > retval( object.size() );
  for( unsigned i = 0; i < object.size(); ++i ) {
    retval[i] = object[permutation[i]];
  }
  return retval;
}

void IntTableau::addAsRow( unsigned row_index,
                           const tableau_vector & row_vector ) {
  copy( row_vector.begin(), row_vector.end(),
        my_matrix[ row_index ].my_entries.begin() );
}

void IntTableau::addAsCol( unsigned col_index,
                           const tableau_vector & col_vector ) {
  for( unsigned i = 0; i <= my_num_rows; ++i ) {
    my_matrix[ i ].my_entries[ col_index ] = col_vector[ i ];
  }
}

unsigned IntTableau::getLowestWeightRow() const {
  unsigned best_row_index = 0;
  int best_weight = std::numeric_limits<int>::max();
#ifdef UMBRA
  string weight_option
    = optionPtrForAlgorithm->get("row_weight")->getString();
  bool increase_dual_cost
    = optionPtrForAlgorithm->get("simple_row_choice") ->isFalse();
#else
  // keep it simple when testing
  string weight_option = "none";
  bool increase_dual_cost = false;
#endif
#ifdef DEBUG_RW
  cout << "-> IntTableau::getLowestWeightRow" << endl;
  cout << " strategy = " << weight_option << endl;
#endif
  for( unsigned i = 1; i <= my_num_rows; i++ ) {
    if( my_matrix[ i ].my_entries[ 0 ] < 0 ) {
      int current_row_weight
        = getRowWeight(i, best_weight, weight_option, increase_dual_cost);
      if( current_row_weight < best_weight ) {
        best_row_index = i;
        best_weight = current_row_weight;
      }
    }
  }
#ifdef DEBUG_RW
  cout << "<- IntTableau::getLowestWeightRow" << endl;
  cout << " best row = " << my_matrix[best_row_index] << endl;
  cout << " best weight = " << best_weight << endl;
#endif
  return best_row_index;
}

unsigned IntTableau::getFirstRow() const {
  unsigned first_row_index = 0;
  for( unsigned i = 1; i <= my_num_rows; ++i ) {
    if( my_matrix[ i ].my_entries[ 0 ] < 0 ) {
      first_row_index = i;
      break;
    }
  }
  return first_row_index;
}

unsigned IntTableau::getBestLexCol( unsigned row_index ) const {
  // only applies to a row at this point
#ifdef DEBUG
  cout << "-> IntTableau::getBestLexCol( " << row_index << " )" << endl;
#endif
  unsigned best_col_index = 0;
  tableau_vector best_col_vector( my_num_rows + 1, TABLEAU_ENTRY_MAX );
  for( unsigned j = 1; j <= my_num_cols; ++j ) {
    if( my_matrix[ row_index].my_entries[ j ] < 0 ) {
      tableau_vector cur_col_vector = getColVector( j );
      if( lexLessThan( cur_col_vector, best_col_vector ) ) {
        best_col_index = j;
        best_col_vector = cur_col_vector;
      }
    }
  }
#ifdef DEBUG
  cout << "<- IntTableau::getBestLexCol, retval = " << best_col_index << endl;
  cout << " best col = " << best_col_vector << endl;
#endif
  return best_col_index;
} // end, getBestLexCol

Rational IntTableau::bestCutFraction( unsigned pivot_row_index,
                                      unsigned pivot_col_index )
  throw(runtime_error) {
#ifdef TRACE_CUTS
  cout << "-> bestCutFraction( " << pivot_row_index
       << ", " << pivot_col_index << " )" << endl;
#endif
  Rational retval( 1, 1 );
  tableau_vector pivot_col_vector = getColVector( pivot_col_index );
  for( unsigned j = 1; j <= my_num_cols; ++j ) {
    tableau_entry_type current_value = my_matrix[ pivot_row_index ].my_entries[ j ];
    if( current_value < 0 ) {
      tableau_entry_type Mbar = 1;
      if( j != pivot_col_index ) {
        Mbar = getMbar( j, pivot_col_index );
      }
      if( Mbar != TABLEAU_ENTRY_MAX ) {
        Rational h_candidate( Mbar, -current_value );
        if( h_candidate.lessThan( retval ) ) {
          retval = h_candidate;
        }
      } // end, Mbar not at maximum value
    } // end, negative entry in pivot row
  } // end, for all pivot row entries
#ifdef TRACE_CUTS
  cout << "<- bestCutFraction, retval = " << retval << endl;
#endif
  return retval;
}

unsigned IntTableau::addCut( unsigned pivot_row_index,
                             unsigned pivot_col_index )
  throw(runtime_error) {
  // assume current pivot value is not -1
  Rational h = bestCutFraction( pivot_row_index, pivot_col_index );
#ifdef DEBUG
  cout << "-> IntTableau::addCut( " << pivot_row_index
       << ", " << pivot_col_index << " )" << endl;
  cout << " cut fraction = " << h << endl;
#endif
  if( h.lessThan(Rational::ONE()) && ! h.equalTo(Rational::ZERO()) ) {
    if ( trace_iterations ) {
      cout << " Adding a cut, fraction = " << h << endl;
#ifdef DEBUG
      debug_print( cout );
#endif
    }
    tableau_vector pivot_row_vector = my_matrix[ pivot_row_index ].my_entries;
    tableau_vector cut_row_vector = makeCut( h, pivot_row_vector );
    if ( trace_iterations ) {
      cout << " pivot row = " << pivot_row_vector << endl;
      cout << "   cut row = " << cut_row_vector << endl;
    }
    ++my_num_rows;
    ++my_num_cuts;
    my_matrix.push_back( matrix_row(header_label( CUT, my_num_cuts ),
                                    cut_row_vector) );
    pivot_row_index = my_num_rows;
    if ( trace_iterations ) {
      cout << "New pivot = [" << pivot_row_index
           << ", " << pivot_col_index
           << "]: " << my_matrix[ pivot_row_index ].my_entries[ pivot_col_index ]
           << endl;
    }
  } // really added a cut
#ifdef DEBUG
  cout << "<- IntTableau::addCut, new pivot = [" << pivot_row_index
       << "," << pivot_col_index
       << "," << my_matrix[ pivot_row_index ].my_entries[ pivot_col_index ] << "]"
       << endl;
  debug_print( cout );
#endif
  return pivot_row_index;
}

void IntTableau::pivot( unsigned pivot_row_index, unsigned pivot_col_index )
  throw(runtime_error) {
#ifdef DEBUG
    cout << "-> IntTableau::pivot( " << pivot_row_index << ", "
         << pivot_col_index
         << " )" << endl;
    debug_print( cout );
#endif

  // save all useful information related to pivot row and column before
  // taking them out of the picture (they will be reintroduced after the row
  // operations are complete)
  assert( my_matrix[ pivot_row_index ].my_entries[ pivot_col_index ] == -1 );
  my_matrix[ pivot_row_index ].my_entries[ pivot_col_index ] = 0;
  tableau_vector pivot_row_vector = my_matrix[ pivot_row_index ].my_entries;
  tableau_vector pivot_col_vector = getColVector( pivot_col_index );
  if ( trace_iterations ) {
    cout << " pivot row vector is:\n" << pivot_row_vector << endl;
    cout << " pivot column vector is:\n" << pivot_col_vector << endl;
  }
  // since the pivot always has value -1 in this algorithm, dividing by it
  // is equivalent to doing negation
  negate<tableau_entry_type> do_negation;
  transform( pivot_row_vector.begin(), pivot_row_vector.end(),
             pivot_row_vector.begin(), do_negation );

  // do row operations
  for( unsigned i = 0; i <= my_num_rows; ++i ) {
    if( pivot_col_vector[ i ] != 0 ) {
#if defined(UMBRA)
      statisticPtrForAlgorithm->get("PivotColEntries")->incr();
#endif
      tableau_vector modified_pivot_row( pivot_row_vector.size() );
      multiply_by multiply_by_pivot_col_entry( pivot_col_vector[ i ] );
      transform( pivot_row_vector.begin(), pivot_row_vector.end(),
                 modified_pivot_row.begin(), multiply_by_pivot_col_entry );
      subtract_using vector_subtraction;
      transform( my_matrix[i].my_entries.begin(),
                 my_matrix[i].my_entries.end(),
                 modified_pivot_row.begin(),
                 my_matrix[i].my_entries.begin(),
                 vector_subtraction );
    }
  }

  // the pivot column vector stays the same (except for the pivot element)
  // because negating and dividing by the pivot is like two negations; thus,
  // we can now insert both pivot row and column (minus the pivot element
  // itself), and finally add a new pivot element
  addAsRow( pivot_row_index, pivot_row_vector );
  addAsCol( pivot_col_index, pivot_col_vector );
  my_matrix[ pivot_row_index].my_entries[ pivot_col_index ] = -1;

  // swap header labels for the pivot row and column
  header_label tmp_header = my_matrix[pivot_row_index].my_label;
  my_matrix[pivot_row_index].my_label = my_col_header[pivot_col_index];
  my_col_header[pivot_col_index] = tmp_header;

  // check to see if a cut has entered the basis, and remove it if so
  if( my_matrix[pivot_row_index].my_label.getType() == CUT ) {
    // turn all entries into 0's (may be inefficient in the long run if
    // there are too many cuts)
    make_zero all_zeros;
    transform( my_matrix[pivot_row_index].my_entries.begin(),
               my_matrix[pivot_row_index].my_entries.end(),
               my_matrix[pivot_row_index].my_entries.begin(),
               all_zeros );
  }
#ifdef DEBUG
    cout << "<- IntTableau::pivot" << endl;
    debug_print( cout );
#endif
} // end, IntTableau::pivot()

IntTableau::OutcomeType IntTableau::pivot_step() throw(runtime_error) {
  OutcomeType retval = DUAL_FEASIBLE;
#ifdef DEBUG
    cout << "-> IntTableau::pivot_step..." << endl;
#endif
  unsigned best_row_index;
#ifdef UMBRA
  int first_frequency
    = optionPtrForAlgorithm->get("first_row_freq")->getInt();
#else
  int first_frequency = 1; // tracing small examples is easier if always
  // picking first eligible row
#endif
  if( first_frequency != 0
      && my_num_iterations % first_frequency == 0 ) {
    best_row_index = getFirstRow();
  }
  else {
    best_row_index = getLowestWeightRow();
  }

  if( best_row_index == 0 ) {
    retval = OPTIMAL;
  }
  else { // not optimal
    unsigned best_col_index = getBestLexCol( best_row_index );
    if( best_col_index == 0 ) {
      retval = INFEASIBLE;
    }
    else { // neither optimal nor infeasible

      if ( trace_iterations ) {
        cout << " pivot is [" << best_row_index
             << ", " << best_col_index << "]: "
             << my_matrix[ best_row_index ].my_entries[ best_col_index ]
             << endl;
      }

      best_row_index = addCut( best_row_index, best_col_index );

      pivot( best_row_index, best_col_index );
      // if ( trace_iterations ) {
      //   cout << "The new tableau is:" << endl;
      //   print( cout );
      //   cout << endl;
      // }
#ifdef DEBUG
      cout << "The new tableau is:" << endl;
      debug_print( cout );
#endif
    } // end, neither optimal nor feasible
  } // end, not optimal
#ifdef DEBUG
    cout << "<- IntTableau::pivot_step, retval = "
         << (retval == OPTIMAL ? "OPTIMAL" :
             (retval == INFEASIBLE ? "INFEASIBLE" : "DUAL_FEASIBLE"))
         << endl;
#endif
  return retval;
}

void IntTableau::dualSimplex(int goal)
  throw(runtime_error) {
  if ( trace_iterations ) {
    cout << " Begin dual simplex"
         << " vars = " << my_num_cols
         << " cnst = " << my_num_rows
         << " goal = " << goal
         << endl;
    print( cout );
    cout << endl;
  }

#ifdef UMBRA
  statisticPtrForAlgorithm->get("SimplexTime")->start();
  int max_iterations = optionPtrForAlgorithm->get("iterations")->getInt();
  int limit_iterations_without_improvement
    = optionPtrForAlgorithm->get("iter_no_improvement")->getInt();
#else
  int max_iterations = std::numeric_limits<int>::max();
  int limit_iterations_without_improvement = std::numeric_limits<int>::max();
#endif
#ifdef TRACE
  cout << "The initial tableau is:" << endl;
  print( cout );
#elif DEBUG > 1
  cout << "-> IntTableau::dualSimplex( " << max_iterations
       << ", " << goal
       << " )"
       << ", iterations without improvement = "
       << limit_iterations_without_improvement
       << endl;
  cout << " the tableau is" << endl;
  debug_print( cout );
#endif // DEBUG > 1
  int current_solution = getSolutionValue();
  int previous_solution = current_solution;
  int iterations_without_improvement = 0;
  double current_time = Time::getUserSeconds();
  double previous_time = current_time;
  double start_time = current_time;
  my_num_iterations = my_num_cuts = 0;
  while( my_outcome == DUAL_FEASIBLE
         && (iterations_without_improvement
             < limit_iterations_without_improvement)
         && my_num_iterations < max_iterations
         && current_solution < goal ) {
#if defined(UMBRA)
    if( Time::timeLimitReached() ) {
      statisticPtrForAlgorithm->get("TimedOut")->makeTrue();
      break;
    }
#endif
    ++my_num_iterations;
    try {
      my_outcome = pivot_step();
    }
    catch( runtime_error & err ) {
      cout << err.what() << " in IntTableau::dualSimplex" << endl;
      my_outcome = DUAL_FEASIBLE;
#if defined(UMBRA)
      statisticPtrForAlgorithm->get("SimplexIter")
        ->incr(my_num_iterations);
#endif
      throw;
    }
    current_solution = getSolutionValue();
    if( current_solution > previous_solution ) {
#if defined(UMBRA)
      if( optionPtrForAlgorithm->get("method")->getString() == "id"
          && optionPtrForAlgorithm->get("id_trace")->isTrue() ) {
        if( iterations_without_improvement > 0 ) {
          cout << "+++"
               << " cost= " << current_solution
               << " iter= " << my_num_iterations
               << " iwoi= " << iterations_without_improvement
               << " cuts= " << my_num_cuts
               << " time= N/A"
               << " max_denom= " << Rational::getMaxDenominator()
               << " goal= " << goal
               << endl;
        }
      }
#endif // defined(UMBRA)
      iterations_without_improvement = 0;
      previous_solution = current_solution;
    }
    else {
      ++iterations_without_improvement;
    }
#if defined(UMBRA)
    if( optionPtrForAlgorithm->get("method")->getString() == "id"
        && optionPtrForAlgorithm->get("id_trace")->isTrue() ) {
      if( my_num_iterations
          % optionPtrForAlgorithm->get("trace_interval")->getInt() == 0 
          && my_num_iterations != 0 ) {
        current_time = Time::getUserSeconds();
        cout << "___"
             << " cost= " <<current_solution
             << " iter= " << my_num_iterations
             << " iwoi= " << iterations_without_improvement
             << " cuts= " << my_num_cuts
             << " time= " << (current_time - previous_time)
             << " max_denom= " << Rational::getMaxDenominator()
             << " goal= " << goal
             << endl;
        previous_time = current_time;
      } // end, do actual trace printout
    } // end, tracing iterations
#else
    current_time = Time::getUserSeconds();
    if ( current_time - previous_time >= print_frequency ) {
        cout << "___"
             << " cost= " <<current_solution
             << " iter= " << my_num_iterations
             << " iwoi= " << iterations_without_improvement
             << " cuts= " << my_num_cuts
             << " time= " << (current_time - start_time)
             << " max_denom= " << Rational::getMaxDenominator()
             << " goal= " << goal
             << endl;
        previous_time = current_time;
    }
#endif
  } // end, while doing pivot steps
    // counted one iteration too many if last iteration was only used to show
    // optimality 
  if( my_outcome == OPTIMAL ) my_num_iterations--;
#ifdef DEBUG
  cout << "<- IntTableau::dualSimplex, solution cost = " << current_solution
       << endl;
  cout << " solution = " << getSolution() << endl;
#endif
#ifdef UMBRA
  statisticPtrForAlgorithm->get("SimplexTime")->stop();
  statisticPtrForAlgorithm->get("SimplexIter")->incr(my_num_iterations);
  if( optionPtrForAlgorithm->get("method")->getString() == "id"
      && optionPtrForAlgorithm->get("id_trace")->isTrue() ) {
    cout << "|||"
         << " cost= " << current_solution
         << " iter= " << my_num_iterations
         << " iwoi= " << iterations_without_improvement
         << " cuts= " << my_num_cuts
         << " time= N/A"
         << " max_denom= " << Rational::getMaxDenominator()
         << " goal= " << goal
         << endl;
  }
  /// @todo Eventually the branch and bound information should be made
  /// accessible via getters so that there's no need to trace it here.
  if( optionPtrForAlgorithm->get("method")->getString() == "bb"
      && optionPtrForAlgorithm->get("bb_trace")->isTrue() ) {
#endif // UMBRA
    string outcome_string
      = (my_outcome == INFEASIBLE) ? "INF"
      : ((my_outcome == OPTIMAL) ? "OPT" : "DLF");
    cout << "  IntDual: cost= " << current_solution
         << " goal= " << goal
         << " iwoi= " << iterations_without_improvement
         << " iter= " << my_num_iterations
         << " cuts= " << my_num_cuts
         << " outcome= " << outcome_string
         << endl;
#ifdef UMBRA
  }
#endif
} // end, dualSimplex

int IntTableau::getSolutionValue() const {
  assert( my_matrix[ 0 ].my_entries[ 0 ] <= 0 );
  return -(my_matrix[ 0 ].my_entries[ 0 ]);
}

tableau_vector IntTableau::getSolution() const {
  // recall that there is no real variable number 0, so we need to shift by 1
  // to get a real solution
  tableau_vector solution = tableau_vector( my_variable_names.size() - 1 );
#ifdef DEBUG
  cout << "-> getSolution, printing solution loop:" << endl;
#endif
  for( unsigned i = 1; i <= my_num_rows; ++i ) {
#ifdef DEBUG
    cout << "  loop iteration " << i
         << " header = " << my_matrix[i].my_label
         << endl;
#endif
    if( my_matrix[i].my_label.getType() == VARIABLE ) {
#ifdef DEBUG
      cout << "   variable found, value = "
           << my_matrix[i].my_entries[0]
           << endl;
#endif
      unsigned int variable_position = my_matrix[i].my_label.getNumber() - 1;
      solution[ variable_position ]
        = my_matrix[i].my_entries[0];
    }
  }
  return solution;
}

name_value_map IntTableau::getVariableValues() const {
  name_value_map solution_map;
  // initialize all variables to have value 0,
  // recall that variables are numbered starting at 1
  const_name_vector_iterator it = my_variable_names.begin();
  ++it;
  for ( ; it != my_variable_names.end(); ++it ) {
    solution_map[*it] = 0;
  }
#ifdef DEBUG
  cout << "-> getVariableValues, printing solution loop:" << endl;
#endif
  for( unsigned i = 1; i <= my_num_rows; ++i ) {
    header_label current_label = my_matrix[i].my_label; 
#ifdef DEBUG
    cout << "  loop iteration " << i
         << " header = " << current_label
         << endl;
#endif
    if( current_label.getType() == VARIABLE ) {
#ifdef DEBUG
      cout << "   variable found, value = "
           << my_matrix[i].my_entries[0]
           << endl;
#endif
      solution_map[current_label.getName()] = my_matrix[i].my_entries[0];
    }
  }
#ifdef DEBUG
  cout << "<- getVariableValues" << endl;
#endif
  return solution_map;
}

ostream & IntTableau::print( ostream & out ) const {
  // row labels are to the right of a | followed by entries for that row,
  // each one column width wide
  const size_t row_label_width = 2 * NUMBER_WIDTH + TAG_WIDTH + 1;
  const size_t column_width = NUMBER_WIDTH + TAG_WIDTH;

  // print blank spaces, a |, and column numbers
  out << setw(row_label_width) << " ";
  out << '|';
  for( unsigned i = 0; i <= my_num_cols; ++i ) {
    out << setw(column_width) << setfill(' ') << right << i;
  }
  out << endl;

  // print column headings
  out << setw(row_label_width) << " ";
  out << '|';
  for( unsigned col = 0; col <= my_num_cols; ++col ) {
    out << setw(column_width) << my_col_header[col];
  }
  out << endl;

  // then comes row 0
//   out << setw(NUMBER_WIDTH) << setfill(' ') << 0;
//   out << setw(TAG_WIDTH) << "T";
//   out << setw(NUMBER_WIDTH) << setfill(' ')
//       << my_matrix[0].my_entries[0] << " |"; 
//   for( unsigned col_index = 0; col_index <= my_num_cols; ++col_index ) {
//     out << setw(column_width) << right <<  my_matrix[0].my_entries[col_index];
//   }
//   out << endl;

  // then a horizontal line:
  out << setw(row_label_width) << setfill('-') << "-";
  out << "|";
  for( unsigned i = 0; i <= my_num_cols; ++i ) {
    out << setw(column_width) << '-';
  }
  out << endl;

  // and the remaining rows
  for( unsigned row_number = 0; row_number <= my_num_rows; ++row_number ) {
    out << setw(NUMBER_WIDTH) << left << setfill(' ') << row_number;
    out << my_matrix[row_number].my_label;
    out << " |";
    for( unsigned col_index = 0; col_index <= my_num_cols; ++col_index ) {
      out << setw(column_width) << right
          << my_matrix[row_number].my_entries[col_index];
    }
    out << endl;
  }
  return out;
}

ostream & IntTableau::debug_print( ostream & out, bool print_cols ) const {
  for( unsigned i = 0; i <= my_num_rows; ++i ) {
    out << " row " << i << " = " << my_matrix[i] << endl;
  }
  if( print_cols ) {
    for( unsigned j = 0; j <= my_num_cols; ++j ) {
      out << " col " << j << " = " << my_col_header[ j ] << " ";
      for( unsigned i = 0; i <= my_num_rows; ++i ) {
        if( my_matrix[ i ].my_entries[ j ] != 0 ) {
          out << "[" << i << "," << my_matrix[ i ].my_entries[ j ] << "]";
        }
      }
    }
  }
  return out;
}

//  [Last modified: 2018 02 27 at 19:38:40 GMT]
