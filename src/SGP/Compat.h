#ifndef __COMPAT_H
#define __COMPAT_H

//
// Portable replacements for the few Win32 and Microsoft C library features
// the original source uses. Not part of the original source.
//

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

// Number of elements of an array. The compiler rejects its use on pointers
// (-Werror=sizeof-pointer-div).
#define lengthof( a ) ( sizeof( a ) / sizeof( ( a )[ 0 ] ) )

// Compile time check
#define CASSERT( name, x ) typedef char compile_time_check_##name[ ( x ) ? 1 : -1 ]

#ifndef __min
#define __min( a, b ) ( ( ( a ) < ( b ) ) ? ( a ) : ( b ) )
#endif
#ifndef __max
#define __max( a, b ) ( ( ( a ) > ( b ) ) ? ( a ) : ( b ) )
#endif
#ifndef min
#define min( a, b ) __min( a, b )
#endif
#ifndef max
#define max( a, b ) __max( a, b )
#endif

#ifndef LOWORD
#define LOWORD( l ) ( (uint16_t)( (uint32_t)( l ) & 0xffff ) )
#endif
#ifndef HIWORD
#define HIWORD( l ) ( (uint16_t)( ( (uint32_t)( l ) >> 16 ) & 0xffff ) )
#endif

// Geometry types, same layout as SGPPoint and SGPRect in Types.h
typedef struct
{
	int32_t x;
	int32_t y;
} POINT;

typedef struct
{
	int32_t left;
	int32_t top;
	int32_t right;
	int32_t bottom;
} RECT;

// Windows has functions with the same names, SDL uses them
#define SetRect SGPSetRect
#define GetCursorPos SGPGetCursorPos

void SetRect( RECT *pRect, int32_t iLeft, int32_t iTop, int32_t iRight, int32_t iBottom );

typedef struct
{
	uint32_t dwLowDateTime;
	uint32_t dwHighDateTime;
} FILETIME;

#ifndef _MAX_PATH
#define _MAX_PATH 260
#endif

// Milliseconds since program start. Wraps around like the Win32 function.
uint32_t SGPGetTickCount( void );
#define GetTickCount SGPGetTickCount

void SGPSleep( uint32_t uiMilliseconds );
#define Sleep SGPSleep

#define OutputDebugString( pString ) fputs( (const char *)( pString ), stderr )

// The random number generator of the Microsoft C library. Other libraries
// return larger numbers, with which the calculations in Random.c overflow, and
// saved games contain a seed.
int SGPrand( void );
void SGPsrand( unsigned int uiSeed );
#undef RAND_MAX
#define RAND_MAX 0x7fff
#undef rand
#define rand SGPrand
#undef srand
#define srand SGPsrand

int SGPstricmp( const char *pString1, const char *pString2 );
int SGPstrnicmp( const char *pString1, const char *pString2, size_t uiCount );
char *SGPstrupr( char *pString );
int SGPwcsicmp( const wchar_t *pString1, const wchar_t *pString2 );
wchar_t *SGPwcsupr( wchar_t *pString );

//
// Wide character functions. The game is compiled with 2 byte wchar_t on all
// systems, like the original. The functions of most C libraries expect
// 4 bytes, therefore all of them are replaced here.
//
CASSERT( wchar_t_has_2_bytes, sizeof( wchar_t ) == 2 );

size_t SGPwcslen( const wchar_t *pString );
wchar_t *SGPwcscpy( wchar_t *pDest, const wchar_t *pSrc );
wchar_t *SGPwcsncpy( wchar_t *pDest, const wchar_t *pSrc, size_t uiCount );
wchar_t *SGPwcscat( wchar_t *pDest, const wchar_t *pSrc );
wchar_t *SGPwcsncat( wchar_t *pDest, const wchar_t *pSrc, size_t uiCount );
int SGPwcscmp( const wchar_t *pString1, const wchar_t *pString2 );
int SGPwcsncmp( const wchar_t *pString1, const wchar_t *pString2, size_t uiCount );
wchar_t *SGPwcschr( const wchar_t *pString, wchar_t Char );
wchar_t *SGPwcsstr( const wchar_t *pString, const wchar_t *pSearch );
wchar_t *SGPwcstok( wchar_t *pString, const wchar_t *pDelimiters );
int32_t SGPwcstol( const wchar_t *pString, wchar_t **ppEnd, int iBase );	// Only base 10

// Supports what the game needs: exactly one number, %d, %ld or %hu, at the
// start of the format. The rest of the format is ignored.
int SGPswscanf( const wchar_t *pString, const wchar_t *pFormat, ... );

// Some C libraries define these as macros
#undef wcslen
#define wcslen SGPwcslen
#undef wcscpy
#define wcscpy SGPwcscpy
#undef wcsncpy
#define wcsncpy SGPwcsncpy
#undef wcscat
#define wcscat SGPwcscat
#undef wcsncat
#define wcsncat SGPwcsncat
#undef wcscmp
#define wcscmp SGPwcscmp
#undef wcsncmp
#define wcsncmp SGPwcsncmp
#undef wcschr
#define wcschr SGPwcschr
#undef wcsstr
#define wcsstr SGPwcsstr
#undef wcstok
#define wcstok SGPwcstok
#undef wcstol
#define wcstol SGPwcstol
#undef swscanf
#define swscanf SGPswscanf

// These would fail at run time, make sure nobody uses them.
// Add a replacement to Compat.c if one of them is needed
#undef wprintf
#define wprintf wprintf_IS_NOT_AVAILABLE
#undef fwprintf
#define fwprintf fwprintf_IS_NOT_AVAILABLE
#undef wcsrchr
#define wcsrchr wcsrchr_IS_NOT_AVAILABLE
#undef wcsspn
#define wcsspn wcsspn_IS_NOT_AVAILABLE
#undef wcscspn
#define wcscspn wcscspn_IS_NOT_AVAILABLE
#undef wcspbrk
#define wcspbrk wcspbrk_IS_NOT_AVAILABLE
#undef wcstod
#define wcstod wcstod_IS_NOT_AVAILABLE
#undef wcstoul
#define wcstoul wcstoul_IS_NOT_AVAILABLE
#undef wmemcpy
#define wmemcpy wmemcpy_IS_NOT_AVAILABLE
#undef wmemset
#define wmemset wmemset_IS_NOT_AVAILABLE
#ifndef __APPLE__	// stdlib.h already forbids them there
#undef mbstowcs
#define mbstowcs mbstowcs_IS_NOT_AVAILABLE
#undef wcstombs
#define wcstombs wcstombs_IS_NOT_AVAILABLE
#endif

#undef stricmp
#undef _stricmp
#undef strnicmp
#undef _strnicmp
#undef strupr
#undef _strupr
#undef wcsicmp
#undef _wcsicmp
#undef wcsupr
#undef _wcsupr
#define stricmp SGPstricmp
#define _stricmp SGPstricmp
#define strnicmp SGPstrnicmp
#define _strnicmp SGPstrnicmp
#define strupr SGPstrupr
#define _strupr SGPstrupr
#define wcsicmp SGPwcsicmp
#define _wcsicmp SGPwcsicmp
#define wcsupr SGPwcsupr
#define _wcsupr SGPwcsupr

//
// Text formatting with the rules of the Microsoft C library, which the texts
// of the game rely on:
//
//                 wide functions     narrow functions
//   %s %c         wide text          narrow text
//   %S %C         narrow text        wide text
//   %hs %hc       narrow text        narrow text
//   %ls %lc       wide text          wide text
//   %ld           32 bit             32 bit
//
// Text is written strictly from left to right. Because of this, the original
// habit of formatting a buffer into itself, swprintf( s, L"%s.", s ), works.
// Unlike the original functions, these get the size of the buffer in
// characters and always terminate the text. They return the number of
// characters written.
//
int SGPswprintf( wchar_t *pDest, size_t uiSize, const wchar_t *pFormat, ... );
int SGPvswprintf( wchar_t *pDest, size_t uiSize, const wchar_t *pFormat, va_list Args );
#define swprintf SGPswprintf
#define vswprintf SGPvswprintf
int SGPsprintf( char *pDest, size_t uiSize, const char *pFormat, ... );
int SGPvsprintf( char *pDest, size_t uiSize, const char *pFormat, va_list Args );
int SGPfprintf( FILE *pFile, const char *pFormat, ... );		// Not more than 4095 characters

// The narrow functions of the original source do not get the size of the buffer
#undef sprintf
#define sprintf( pDest, ... ) SGPsprintf( pDest, SIZE_MAX, __VA_ARGS__ )
#undef vsprintf
#define vsprintf( pDest, pFormat, Args ) SGPvsprintf( pDest, SIZE_MAX, pFormat, Args )
#undef fprintf
#define fprintf SGPfprintf

#endif
