#ifndef NOSTD_UTILS_H
#define NOSTD_UTILS_H

void ns_memcpy(char* dst, char* src, int len) {
	if (len <= 0) { return; }
    
    while (len) {
        len--;
        dst[len] = src[len];
    }
}

#endif /* NOSTD_UTILS_H */

