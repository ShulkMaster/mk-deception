#include "cri/svm.h"
#include "cri/sj.h"

void SJERR_CallErr(const char* message)
{
    SVM_CallErr1(message);
}
