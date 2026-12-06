#ifndef VAL_STRUCT_HPP
#define VAL_STRUCT_HPP

#include <cstdint>

struct VAL{
    struct{ // 値
        int64_t A;
        int64_t B;
    }NUM;
    struct{ // 有効数字
        int64_t A;
        int64_t B;
    }SIGFIG;
};

struct DVAL{
    struct{
        long double A;
    }NUM;
    struct{
        int64_t A;
    }SIGFIG;
};

#endif // VAL_STRUCT_HPP