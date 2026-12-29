#ifndef __COMPAT_H
#define __COMPAT_H

//
// Portable replacements for the few Win32 and Microsoft C library features
// the original source uses. Not part of the original source.
//

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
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

// Milliseconds since program start. Wraps around like the Win32 function.
uint32_t SGPGetTickCount( void );
#define GetTickCount SGPGetTickCount

void SGPSleep( uint32_t uiMilliseconds );
#define Sleep SGPSleep

int SGPstricmp( const char *pString1, const char *pString2 );
int SGPstrnicmp( const char *pString1, const char *pString2, size_t uiCount );
char *SGPstrupr( char *pString );
int SGPwcsicmp( const wchar_t *pString1, const wchar_t *pString2 );
wchar_t *SGPwcsupr( wchar_t *pString );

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

#endif
