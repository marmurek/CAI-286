#ifndef _TYPEDEF_H_ 
#define _TYPEDEF_H_ 

/* Fixed-width types keep the 8051 sizes (int = 16 bit) in the PC emulator build. */
#include <stdint.h>

typedef uint16_t U16; 
typedef uint16_t uint16; 
typedef uint16_t UINT; 
typedef uint16_t uint; 
typedef uint16_t UINT16; 
typedef uint16_t WORD; 
typedef uint16_t word; 
typedef int16_t int16; 
typedef int16_t INT16; 
typedef uint32_t uint32; 
typedef uint32_t UINT32; 
typedef uint32_t DWORD; 
typedef uint32_t dword; 
typedef int32_t int32; 
typedef int32_t INT32; 
typedef signed char int8; 
typedef signed char INT8; 
typedef unsigned char byte; 
typedef unsigned char BYTE; 
typedef unsigned char uchar; 
typedef unsigned char U8; 
typedef unsigned char UINT8; 
typedef unsigned char uint8; 
typedef unsigned char BOOL; 

#endif
