#ifndef CONVERTER_HPP
#define CONVERTER_HPP

#include "value.hpp"

class DVAL_to_VAL_Converter {
public:
    void convert( const DVAL* dval, VAL* val ){
        double numerator = dval->value;
        
        
    }
private:
};

class VAL_to_DVAL_Converter {
public:

private:
    VAL val{};
    DVAL dval{};
};

#endif // CONVERTER_HPP