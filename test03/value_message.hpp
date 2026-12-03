#ifndef VALUE_HPP
#define VALUE_HPP

#include <cstdint>

// 計算用データ
struct VAL {
    int32_t numerator = 0;
    int32_t denominator = 1;
    struct {
        int32_t number_sigfig_numerator = 0;
        int32_t number_sigfig_denominator = 0;
        int32_t number_sigfig_result = 0;
    } fraction;
};

// 入力／出力用データ
struct DVAL {
    long double value = 0.0;
    int32_t number_sigfig = 0;
};

#endif // VALUE_HPP