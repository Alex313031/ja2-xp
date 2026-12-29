#ifndef __LANGUAGE_DEFINES_H
#define __LANGUAGE_DEFINES_H

//ONLY ONE OF THESE CAN BE DEFINED AT A TIME!

// The build system normally defines the language, see JA2_LANGUAGE in CMakeLists.txt
#if !defined( ENGLISH ) && !defined( GERMAN ) && !defined( RUSSIAN ) && !defined( DUTCH ) && !defined( POLISH ) && !defined( FRENCH ) && !defined( ITALIAN )
	#define ENGLISH
#endif
//#define GERMAN
//#define RUSSIAN
//#define DUTCH
//#define POLISH

#define BLOOD_N_GORE_ENABLED



//if the language represents words as single chars
#ifdef TAIWAN
	#define	SINGLE_CHAR_WORDS
#endif

#endif