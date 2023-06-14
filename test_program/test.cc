
#include <boost/dynamic_bitset.hpp>
#include <fstream>
#include <inttypes.h>
#include <iostream>
#include <random>
#include <sstream>

int
    main( int argc, char const *argv[] ) {
    boost::dynamic_bitset<> n1( 8 );
    boost::dynamic_bitset<> n2( 8 );

    n1.set( 0 );
    n1.set( 2 );
    n1.set( 4 );
    n1.set( 6 );
    n2.set( 1 );
    n2.set( 3 );
    n2.set( 5 );
    n2.set( 7 );
    n1.append( n2 );
    std::cout << n1 << std::endl;


    return 0;
}
