#include "Compat.h"

#include <SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <wctype.h>


uint32_t SGPGetTickCount( void )
{
	return SDL_GetTicks();
}


void SGPSleep( uint32_t uiMilliseconds )
{
	SDL_Delay( uiMilliseconds );
}


int SGPstrnicmp( const char *pString1, const char *pString2, size_t uiCount )
{
	for ( ; uiCount != 0; pString1++, pString2++, uiCount-- )
	{
		int i1 = tolower( (unsigned char)*pString1 );
		int i2 = tolower( (unsigned char)*pString2 );

		if ( i1 != i2 )
			return i1 - i2;
		if ( i1 == '\0' )
			break;
	}
	return 0;
}


int SGPstricmp( const char *pString1, const char *pString2 )
{
	return SGPstrnicmp( pString1, pString2, SIZE_MAX );
}


char *SGPstrupr( char *pString )
{
	char *p;

	for ( p = pString; *p != '\0'; p++ )
		*p = (char)toupper( (unsigned char)*p );
	return pString;
}


int SGPwcsicmp( const wchar_t *pString1, const wchar_t *pString2 )
{
	for ( ; ; pString1++, pString2++ )
	{
		wint_t i1 = towlower( *pString1 );
		wint_t i2 = towlower( *pString2 );

		if ( i1 != i2 )
			return i1 < i2 ? -1 : 1;
		if ( i1 == L'\0' )
			return 0;
	}
}


wchar_t *SGPwcsupr( wchar_t *pString )
{
	wchar_t *p;

	for ( p = pString; *p != L'\0'; p++ )
		*p = (wchar_t)towupper( *p );
	return pString;
}


///////////////////////////////////////////////////////////////////////////////
// Text formatting
///////////////////////////////////////////////////////////////////////////////

// Text buffer or format string of either character type
typedef struct
{
	char    *pNarrow;	// Only one of the two is set
	wchar_t *pWide;
	size_t   uiPos;
	size_t   uiSize;
} TEXT_BUFFER;


static void PutChar( TEXT_BUFFER *pBuffer, wchar_t Char )
{
	if ( pBuffer->uiPos + 1 >= pBuffer->uiSize )
		return;		// Full, keep room for the terminator

	if ( pBuffer->pWide )
		pBuffer->pWide[ pBuffer->uiPos ] = Char;
	else
		pBuffer->pNarrow[ pBuffer->uiPos ] = (unsigned)Char < 0x100 ? (char)Char : '?';
	pBuffer->uiPos++;
}


static void PutPadding( TEXT_BUFFER *pBuffer, int iCount )
{
	for ( ; iCount > 0; iCount-- )
		PutChar( pBuffer, L' ' );
}


static void PutText( TEXT_BUFFER *pBuffer, const char *pNarrow, const wchar_t *pWide, int iWidth, int iPrecision, int fLeft )
{
	int iLength = 0;
	int iPos;

	// The length must be known before the first character is written, because
	// source and destination may be the same buffer
	while ( ( iPrecision < 0 || iLength < iPrecision ) && ( pWide ? pWide[ iLength ] != L'\0' : pNarrow[ iLength ] != '\0' ) )
		iLength++;

	if ( !fLeft )
		PutPadding( pBuffer, iWidth - iLength );
	for ( iPos = 0; iPos < iLength; iPos++ )
		PutChar( pBuffer, pWide ? pWide[ iPos ] : (wchar_t)(unsigned char)pNarrow[ iPos ] );
	if ( fLeft )
		PutPadding( pBuffer, iWidth - iLength );
}


static wchar_t FormatChar( const char *pNarrow, const wchar_t *pWide, size_t uiPos )
{
	return pWide ? pWide[ uiPos ] : (wchar_t)(unsigned char)pNarrow[ uiPos ];
}


static int FormatText( TEXT_BUFFER *pBuffer, const char *pNarrowFormat, const wchar_t *pWideFormat, va_list Args )
{
	size_t uiPos = 0;
	wchar_t Char;

	if ( pBuffer->uiSize == 0 )
		return 0;

	while ( ( Char = FormatChar( pNarrowFormat, pWideFormat, uiPos++ ) ) != L'\0' )
	{
		char    zSpec[ 32 ] = "%";	// The same specification for snprintf
		char    zNumber[ 400 ];			// Large enough for %f of any double
		size_t  uiSpecLength = 1;
		int     fLeft = 0;
		int     iWidth = 0;
		int     iPrecision = -1;
		int     iTextSize = 0;			// -1: %h, 1: %l or %w
		int     fInt64 = 0;
		int     fWideText;

		if ( Char != L'%' )
		{
			PutChar( pBuffer, Char );
			continue;
		}

		// Flags
		while ( ( Char = FormatChar( pNarrowFormat, pWideFormat, uiPos ) ) != L'\0' && wcschr( L"-+ #0", Char ) != NULL )
		{
			if ( Char == L'-' )
				fLeft = 1;
			if ( uiSpecLength < 8 )
				zSpec[ uiSpecLength++ ] = (char)Char;
			uiPos++;
		}

		// Width
		if ( Char == L'*' )
		{
			iWidth = va_arg( Args, int );
			if ( iWidth < 0 )
			{
				fLeft = 1;
				zSpec[ uiSpecLength++ ] = '-';
				iWidth = -iWidth;
			}
			uiPos++;
		}
		while ( ( Char = FormatChar( pNarrowFormat, pWideFormat, uiPos ) ) >= L'0' && Char <= L'9' )
		{
			if ( iWidth < 1000 )
				iWidth = iWidth * 10 + ( Char - L'0' );
			uiPos++;
		}

		// Precision
		if ( Char == L'.' )
		{
			iPrecision = 0;
			uiPos++;
			if ( FormatChar( pNarrowFormat, pWideFormat, uiPos ) == L'*' )
			{
				iPrecision = va_arg( Args, int );
				uiPos++;
			}
			while ( ( Char = FormatChar( pNarrowFormat, pWideFormat, uiPos ) ) >= L'0' && Char <= L'9' )
			{
				if ( iPrecision < 1000 )
					iPrecision = iPrecision * 10 + ( Char - L'0' );
				uiPos++;
			}
		}

		// Size
		if ( Char == L'I' && FormatChar( pNarrowFormat, pWideFormat, uiPos + 1 ) == L'6' && FormatChar( pNarrowFormat, pWideFormat, uiPos + 2 ) == L'4' )
		{
			fInt64 = 1;
			uiPos += 3;
		}
		else if ( Char == L'h' )
		{
			iTextSize = -1;
			uiPos++;
		}
		else if ( Char == L'l' || Char == L'L' || Char == L'w' )
		{
			iTextSize = 1;
			uiPos++;
		}

		Char = FormatChar( pNarrowFormat, pWideFormat, uiPos );
		if ( Char == L'\0' )
			break;
		uiPos++;

		switch ( Char )
		{
			case L's':
			case L'c':
			case L'S':
			case L'C':
				if ( iTextSize != 0 )
					fWideText = iTextSize > 0;
				else
					fWideText = ( pWideFormat != NULL ) == ( Char == L's' || Char == L'c' );

				if ( Char == L'c' || Char == L'C' )
				{
					int iChar = va_arg( Args, int );

					if ( !fLeft )
						PutPadding( pBuffer, iWidth - 1 );
					PutChar( pBuffer, fWideText ? (wchar_t)iChar : (wchar_t)(unsigned char)iChar );
					if ( fLeft )
						PutPadding( pBuffer, iWidth - 1 );
				}
				else if ( fWideText )
				{
					const wchar_t *pText = va_arg( Args, const wchar_t * );

					PutText( pBuffer, NULL, pText ? pText : L"(null)", iWidth, iPrecision, fLeft );
				}
				else
				{
					const char *pText = va_arg( Args, const char * );

					PutText( pBuffer, pText ? pText : "(null)", NULL, iWidth, iPrecision, fLeft );
				}
				break;

			case L'd':
			case L'i':
			case L'u':
			case L'o':
			case L'x':
			case L'X':
				// The precision must only be given if there is one, it turns off the 0 flag
				uiSpecLength += snprintf( zSpec + uiSpecLength, sizeof( zSpec ) - uiSpecLength, iPrecision >= 0 ? "*.*" : "*" );
				if ( fInt64 )
				{
					uiSpecLength += snprintf( zSpec + uiSpecLength, sizeof( zSpec ) - uiSpecLength, "ll" );
				}
				zSpec[ uiSpecLength++ ] = (char)Char;
				zSpec[ uiSpecLength ] = '\0';
				iWidth = __min( iWidth, 300 );
				iPrecision = __min( iPrecision, 300 );
				if ( fInt64 )
				{
					long long iValue = va_arg( Args, long long );

					if ( iPrecision >= 0 )
						snprintf( zNumber, sizeof( zNumber ), zSpec, iWidth, iPrecision, iValue );
					else
						snprintf( zNumber, sizeof( zNumber ), zSpec, iWidth, iValue );
				}
				else
				{
					int iValue = va_arg( Args, int );

					if ( iTextSize < 0 )
						iValue = ( Char == L'd' || Char == L'i' ) ? (short)iValue : (unsigned short)iValue;
					if ( iPrecision >= 0 )
						snprintf( zNumber, sizeof( zNumber ), zSpec, iWidth, iPrecision, iValue );
					else
						snprintf( zNumber, sizeof( zNumber ), zSpec, iWidth, iValue );
				}
				PutText( pBuffer, zNumber, NULL, 0, -1, 0 );
				break;

			case L'f':
			case L'e':
			case L'E':
			case L'g':
			case L'G':
				zSpec[ uiSpecLength++ ] = '*';
				zSpec[ uiSpecLength++ ] = '.';
				zSpec[ uiSpecLength++ ] = '*';
				zSpec[ uiSpecLength++ ] = (char)Char;
				zSpec[ uiSpecLength ] = '\0';
				snprintf( zNumber, sizeof( zNumber ), zSpec, __min( iWidth, 300 ), iPrecision < 0 ? 6 : __min( iPrecision, 50 ), va_arg( Args, double ) );
				PutText( pBuffer, zNumber, NULL, 0, -1, 0 );
				break;

			case L'p':
				snprintf( zNumber, sizeof( zNumber ), "%p", va_arg( Args, void * ) );
				PutText( pBuffer, zNumber, NULL, iWidth, -1, fLeft );
				break;

			default:
				// This includes "%%". Like the original, print unknown characters as they are.
				PutChar( pBuffer, Char );
				break;
		}
	}

	if ( pBuffer->pWide )
		pBuffer->pWide[ pBuffer->uiPos ] = L'\0';
	else
		pBuffer->pNarrow[ pBuffer->uiPos ] = '\0';
	return (int)pBuffer->uiPos;
}


int SGPvswprintf( wchar_t *pDest, size_t uiSize, const wchar_t *pFormat, va_list Args )
{
	TEXT_BUFFER Buffer = { NULL, pDest, 0, uiSize };

	return FormatText( &Buffer, NULL, pFormat, Args );
}


int SGPswprintf( wchar_t *pDest, size_t uiSize, const wchar_t *pFormat, ... )
{
	va_list Args;
	int iLength;

	va_start( Args, pFormat );
	iLength = SGPvswprintf( pDest, uiSize, pFormat, Args );
	va_end( Args );
	return iLength;
}


int SGPvsprintf( char *pDest, size_t uiSize, const char *pFormat, va_list Args )
{
	TEXT_BUFFER Buffer = { pDest, NULL, 0, uiSize };

	return FormatText( &Buffer, pFormat, NULL, Args );
}


int SGPsprintf( char *pDest, size_t uiSize, const char *pFormat, ... )
{
	va_list Args;
	int iLength;

	va_start( Args, pFormat );
	iLength = SGPvsprintf( pDest, uiSize, pFormat, Args );
	va_end( Args );
	return iLength;
}
