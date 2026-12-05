#ifndef MW_MWMEM_MULTITHREAD_H
#define MW_MWMEM_MULTITHREAD_H

#ifdef VERSION_GQNE5D
void priv_mwMem_CritSecEnter(void);
void priv_mwMem_CritSecExit(void);
#endif
#ifdef VERSION_SLUS_208_81
#define priv_mwMem_CritSecEnter()
#define priv_mwMem_CritSecExit()
#endif

#endif
