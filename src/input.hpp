#ifndef INPUT_HPP
#define INPUT_HPP

#include "value.hpp"
#include <cstdint>

class Input {
public:
    // 分数を入力する。分母が 0 の場合は値を変更せず false を返す
    bool input_fraction(int32_t numerator, int32_t denominator, int32_t number_sigfig_numerator, int32_t number_sigfig_denominator, int32_t number_sigfig_result)
    {
        if (denominator == 0) {
            return false;
        }
        val.numerator = numerator;
        val.denominator = denominator;
        val.fraction.number_sigfig_numerator = number_sigfig_numerator;
        val.fraction.number_sigfig_denominator = number_sigfig_denominator;
        val.fraction.number_sigfig_result = number_sigfig_result;
        return true;
    }

    bool input_decimal(double decimal, int32_t number_sigfig)
    {
        dval.value = decimal;
        dval.number_sigfig = number_sigfig;
        return true;
    }

    VAL get_val() const { return val; }
    DVAL get_dval() const { return dval; }

private:
    VAL val{};
    DVAL dval{};
};

#endif // INPUT_HPP
