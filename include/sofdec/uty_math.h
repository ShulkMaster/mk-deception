#ifndef MKD_SOFDEC_UTY_MATH_H
#define MKD_SOFDEC_UTY_MATH_H

unsigned int UTY_MulDiv(int multiplicand, int multiplier, int divisor);
long long UTY_MulDivRound64(long long value, long long scale,
                            long long divisor);
int UTY_CmpTime(int count1, int scale1, int count2, int scale2);

#endif
