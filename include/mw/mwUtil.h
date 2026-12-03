#ifndef MW_MWUTIL_H
#define MW_MWUTIL_H

template <class T>
T mwRoundUp(T value, unsigned int alignment)
{
    return (value + alignment - 1) & ~static_cast<T>(alignment - 1);
}

#endif
