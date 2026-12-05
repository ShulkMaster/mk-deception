#ifndef MK_FLOAT_LIMITS_H
#define MK_FLOAT_LIMITS_H

#ifdef VERSION_GQNE5D
extern float __float_max[];
#define MK_FLT_MAX (__float_max[0])
#endif

#ifdef VERSION_SLUS_208_81
#define MK_FLT_MAX 3.40282347e+38f
#endif

#endif
