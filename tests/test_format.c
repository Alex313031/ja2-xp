// Checks the Microsoft formatting rules of Compat.c
#include "Compat.h"

#include <stdio.h>
#include <string.h>

static int giFailed = 0;

#define CHECKW( expected, ... ) \
	do { \
		wchar_t z[ 200 ]; \
		int n = SGPswprintf( z, lengthof( z ), __VA_ARGS__ ); \
		if ( wcscmp( z, expected ) != 0 || n != (int)wcslen( expected ) ) \
		{ \
			printf( "line %d: got \"%ls\", expected \"%ls\"\n", __LINE__, z, expected ); \
			giFailed++; \
		} \
	} while ( 0 )

#define CHECK( expected, ... ) \
	do { \
		char z[ 200 ]; \
		int n = SGPsprintf( z, lengthof( z ), __VA_ARGS__ ); \
		if ( strcmp( z, expected ) != 0 || n != (int)strlen( expected ) ) \
		{ \
			printf( "line %d: got \"%s\", expected \"%s\"\n", __LINE__, z, expected ); \
			giFailed++; \
		} \
	} while ( 0 )

#define CHECK_TRUE( x ) \
	do { if ( !( x ) ) { printf( "line %d: %s\n", __LINE__, #x ); giFailed++; } } while ( 0 )

int main( void )
{
	wchar_t zBuffer[ 20 ] = L"Ivan";
	wchar_t zSmall[ 6 ];

	// Text
	CHECKW( L"Ivan narrow", L"%s %S", L"Ivan", "narrow" );
	CHECKW( L"a wide", L"%hs %ls", "a", L"wide" );
	CHECK( "narrow Ivan", "%s %S", "narrow", L"Ivan" );
	CHECK( "a wide", "%hs %ls", "a", L"wide" );
	CHECKW( L"\x0418\x0432\x0430\x043d \x00e4", L"%s %c", L"\x0418\x0432\x0430\x043d", 0xe4 );
	CHECKW( L"  ab|ab  |ab", L"%4s|%-4s|%.2s", L"ab", L"ab", L"abc" );
	CHECKW( L"   ab", L"%*s", 5, L"ab" );
	CHECK( "ab          |", "%-12ls|", L"ab" );

	// Numbers
	CHECKW( L"5 05  5 -7 +3  4", L"%d %02d %2d %d %+d % d", 5, 5, 5, -7, 3, 4 );
	CHECKW( L"-1 4294967295 ff", L"%ld %lu %x", -1, 0xffffffffu, 255 );
	CHECKW( L"00012", L"%5.5d", 12 );
	CHECKW( L"1.50 2.3 0.10", L"%3.02f %1.1f %.2f", 1.5, 2.25 + 0.01, 0.1 );
	CHECKW( L"100% $5", L"%d%% $%d", 100, 5 );
	CHECKW( L"65535 -1", L"%hu %hd", -1, -1 );
	CHECKW( L"1099511627776 7", L"%I64d %d", 1099511627776LL, 7 );

	// Unknown specifications print the character
	CHECKW( L"100k", L"100%k" );

	// A buffer formatted into itself
	SGPswprintf( zBuffer, lengthof( zBuffer ), L"%s, %d", zBuffer, 42 );
	CHECK_TRUE( wcscmp( zBuffer, L"Ivan, 42" ) == 0 );

	// Text which is too long is cut
	CHECK_TRUE( SGPswprintf( zSmall, lengthof( zSmall ), L"%s", L"1234567890" ) == 5 );
	CHECK_TRUE( wcscmp( zSmall, L"12345" ) == 0 );

	CHECK_TRUE( stricmp( "ABC", "abc" ) == 0 && stricmp( "ab", "abc" ) < 0 && strnicmp( "ABx", "aby", 2 ) == 0 );
	CHECK_TRUE( wcsicmp( L"ABC", L"abc" ) == 0 && wcsicmp( L"b", L"A" ) > 0 );

	printf( "%d checks failed\n", giFailed );
	return giFailed != 0;
}
