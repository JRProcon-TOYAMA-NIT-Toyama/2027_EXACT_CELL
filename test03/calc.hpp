#ifndef CALC_HPP_
#define CALC_HPP_

#include "value_message.hpp"
#include "sigfigresolver.hpp"

class Calculator : public SigFigResolver{
public:
    Calculator(){}
    ~Calculator(){}

    VAL add( const VAL a, const VAL b )
    {
        VAL result;
        result.numerator = a.numerator*b.denominator + b.numerator*a.denominator;
        result.denominator = a.denominator*b.denominator;    
        return result;
    }
    VAL sub( const VAL a, const VAL b )
    {
        VAL result;
        result.numerator = a.numerator*b.denominator - b.numerator*a.denominator;
        result.denominator = a.denominator*b.denominator;
        return result;
    }
    VAL mul( const VAL a, const VAL b )
    {
        VAL result;
        result.numerator = a.numerator*b.numerator;
        result.denominator = a.denominator*b.denominator;
        return result;
    }
    VAL div( const VAL a, const VAL b )
    {
        VAL result;
        result.numerator = a.numerator*b.denominator;
        result.denominator = a.denominator*b.numerator;
        return result;
    }

private:

};

#endif // CALC_HPP_