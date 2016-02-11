## makefile for a more general version of IntDual
## @author Matt Stallmann, 2005/03/23
## $Id: makefile 27 2012-05-28 21:58:43Z mfms $

CCC = g++
CFLAGS = -g -Wall
OFLAGS = -O3 # optimization flags, can be changed (e.g., need to be erased for debugging
DFLAGS =	 # debugging flags (to be set on the command line)

EXECS = IntDual lpx_converter
TEST_EXECS = test_LP_IO
TESTS = test_LP_IO test_IntDual

GLOBAL_HEADERS = Definitions.h makefile

.cpp.o:
	$(CCC) $(CFLAGS) $(DFLAGS) $(OFLAGS) -c $<

all: $(EXECS)

IntDual: IntDual.o Rational.o IntTableau.o LP_IO.o options.o Time.o makefile
	$(CCC) $(DFLAGS) $(OFLAGS) -o IntDual $(READER_OBJS) Rational.o IntTableau.o IntDual.o LP_IO.o Time.o options.o

lpx_converter: lpx_converter.o
	$(CCC) -o lpx_converter lpx_converter.cpp

lpx_converter.o: lpx_converter.cpp

test_LP_IO: test_LP_IO.o LP_IO.o
	$(CCC) $(DFLAGS) $(LFLAGS) -o test_LP_IO test_LP_IO.o LP_IO.o

test_LP_IO.o: $(GLOBAL_HEADERS) test_LP_IO.cpp LP_IO.h

LP_IO.o: $(GLOBAL_HEADERS) LP_IO.cpp LP_IO.h

IntTableau.o: IntTableau.cpp IntTableau.h Time.h Rational.h Definitions.h makefile

options.o: options.cpp options.h makefile

IntTableau_umbra.o: IntTableau.cpp IntTableau.h $(GLOBAL_HEADERS) $(READER_HEADERS) Time.h Rational.h makefile
	$(CCC) $(CFLAGS) $(DFLAGS) -c -DUMBRA IntTableau.cpp -o IntTableau_umbra.o

Rational.o: Rational.cpp Rational.h Definitions.h makefile

IntDual.o: IntDual.cpp IntTableau.h Rational.h Definitions.h makefile

BigInt.o: BigInt.cpp BigInt.h makefile

CmdLine.o: CmdLine.cpp CmdLine.h makefile

SetProperties.o: SetProperties.cpp $(GLOBAL_HEADERS) makefile

Options.o: Options.cpp Options.h makefile

Statistics.o: Statistics.cpp Statistics.h makefile

Time.o: Time.cpp Time.h makefile

clean:
	rm -rf *.o $(EXECS) $(TEST_EXECS)

install: $(EXECS)
	cp $(EXECS) ../bin
	make clean

version:
	sed '/^[/][/]/s/[$$]//g' doxygen_page.h > tmp
	mv tmp doxygen_page.h
	echo -n '// new version $$Rev$$: ' >> doxygen_page.h
	date -u >> doxygen_page.h
	svn commit
	make
	make install
