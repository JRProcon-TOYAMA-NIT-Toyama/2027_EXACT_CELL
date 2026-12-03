#ifndef CALC_HPP_
#define CALC_HPP_

#include "value_message.hpp"
#include "sigfigresolver.hpp"

class Calculator : public SigFigResolver{
public:
    Calculator(){}
    ~Calculator(){}

    VAL val_add( const VAL a, const VAL b )
    {
        VAL result;
        int32_t tmp_sigfig[3];
        int32_t tmp_val[3];
        mul(a.numerator,
            b.denominator,
            a.fraction.number_sigfig_numerator,
            b.fraction.number_sigfig_denominator,
            &tmp_val[0],
            &tmp_sigfig[0]
        );
        mul(b.numerator,
            a.denominator,
            b.fraction.number_sigfig_numerator,
            a.fraction.number_sigfig_denominator,
            &tmp_val[1],
            &tmp_sigfig[1]
        );
        mul(a.denominator,
            b.denominator,
            a.fraction.number_sigfig_denominator,
            b.fraction.number_sigfig_denominator,
            &tmp_val[2],
            &tmp_sigfig[2]
        );
        add(tmp_val[0],
            tmp_val[1],
            tmp_sigfig[0],
            tmp_sigfig[1],
            &result.numerator,
            &result.fraction.number_sigfig_numerator
        );
        result.denominator = tmp_val[2];
        result.fraction.number_sigfig_denominator = tmp_sigfig[2];

        return result;
    }
    VAL val_sub( const VAL a, const VAL b )
    {
        VAL result;
        int32_t tmp_sigfig[3];
        int32_t tmp_val[3];

        mul(a.numerator,
            b.denominator,
            a.fraction.number_sigfig_numerator,
            b.fraction.number_sigfig_denominator,
            &tmp_val[0],
            &tmp_sigfig[0]
        );
        mul(b.numerator,
            a.denominator,
            b.fraction.number_sigfig_numerator,
            a.fraction.number_sigfig_denominator,
            &tmp_val[1],
            &tmp_sigfig[1]
        );
        sub(tmp_val[0],
            tmp_val[1],
            tmp_sigfig[0],
            tmp_sigfig[1],
            &result.numerator,
            &result.fraction.number_sigfig_numerator
        );
        mul(a.denominator,
            b.denominator,
            a.fraction.number_sigfig_denominator,
            b.fraction.number_sigfig_denominator,
            &tmp_val[2],
            &tmp_sigfig[2]
        );
        result.denominator = tmp_val[2];
        result.fraction.number_sigfig_denominator = tmp_sigfig[2];

        return result;
    }
    VAL val_mul( const VAL a, const VAL b )
    {
        VAL result;
        int32_t tmp_sigfig[2];
        int32_t tmp_val[2];
        mul(a.numerator,
            b.numerator,
            a.fraction.number_sigfig_numerator,
            b.fraction.number_sigfig_numerator,
            &tmp_val[0],
            &tmp_sigfig[0]
        );
        mul(a.denominator,
            b.denominator,
            a.fraction.number_sigfig_denominator,
            b.fraction.number_sigfig_denominator,
            &tmp_val[1],
            &tmp_sigfig[1]
        );
        result.numerator = tmp_val[0];
        result.fraction.number_sigfig_numerator = tmp_sigfig[0];
        result.denominator = tmp_val[1];
        result.fraction.number_sigfig_denominator = tmp_sigfig[1];

        return result;
    }
    VAL val_div( const VAL a, const VAL b )
    {
        VAL result;
        int32_t tmp_sigfig[2];
        int32_t tmp_val[2];

        mul(a.numerator,
            b.denominator,
            a.fraction.number_sigfig_numerator,
            b.fraction.number_sigfig_denominator,
            &tmp_val[0],
            &tmp_sigfig[0]
        );
        mul(a.denominator,
            b.numerator,
            a.fraction.number_sigfig_denominator,
            b.fraction.number_sigfig_numerator,
            &tmp_val[1],
            &tmp_sigfig[1]
        );
        result.numerator = tmp_val[0];
        result.fraction.number_sigfig_numerator = tmp_sigfig[0];
        result.denominator = tmp_val[1];
        result.fraction.number_sigfig_denominator = tmp_sigfig[1];

        return result;
    }

private:

};

#endif // CALC_HPP_