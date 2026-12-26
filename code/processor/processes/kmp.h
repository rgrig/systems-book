#if !defined KMP_H
#define KMP_H

void kmp_precompute(char * needle);
void kmp_free();
int kmp_find(int (*get)());

#endif
