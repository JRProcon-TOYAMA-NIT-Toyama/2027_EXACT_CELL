#ifndef VALUES_HPP
#define VALUES_HPP

#include <cstdint>

// 計算用データ
struct VAL {
    int32_t numerator;
    int32_t denominator;
    struct {
        int32_t number_sigfig_numerator;
        int32_t number_sigfig_denominator;
        int32_t number_sigfig_result;
    } fraction;
};

// 入力／出力用データ
struct DVAL{
    double value;
    int32_t number_sigfig;
};

#endif // VALUES_HPP