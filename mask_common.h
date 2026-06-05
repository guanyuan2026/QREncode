/*
 * qrencode - QR Code encoder
 *
 * Shared masking utilities for QR and Micro QR codes.
 */

#ifndef __MASK_COMMON_H__
#define __MASK_COMMON_H__

#include <stdlib.h>
#include <string.h>

/*
 * MASKMAKER_COUNTED: apply a mask pattern and count black modules.
 * Returns the count via the int variable 'b'.
 */
#define MASKMAKER_COUNTED(__exp__) \
	int x, y;\
	int b = 0;\
\
	for(y=0; y<width; y++) {\
		for(x=0; x<width; x++) {\
			if(*s & 0x80) {\
				*d = *s;\
			} else {\
				*d = *s ^ ((__exp__) == 0);\
			}\
			b += (int)(*d & 1);\
			s++; d++;\
		}\
	}\
	return b;

/*
 * MASKMAKER_VOID: apply a mask pattern without counting.
 */
#define MASKMAKER_VOID(__exp__) \
	int x, y;\
\
	for(y=0; y<width; y++) {\
		for(x=0; x<width; x++) {\
			if(*s & 0x80) {\
				*d = *s;\
			} else {\
				*d = *s ^ ((__exp__) == 0);\
			}\
			s++; d++;\
		}\
	}

/*
 * Allocate a mask buffer and apply a given mask function, returning NULL on failure.
 */
static inline unsigned char *mask_alloc_and_apply(int width, unsigned char *frame,
	void (*maskFn)(int, const unsigned char *, unsigned char *))
{
	unsigned char *masked;
	masked = (unsigned char *)malloc(width * width);
	if(masked == NULL) return NULL;
	maskFn(width, frame, masked);
	return masked;
}

#endif /* __MASK_COMMON_H__ */
