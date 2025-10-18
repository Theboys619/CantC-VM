#pragma once

#include "common.h"
#include "values/object.h"
#include "values/functions.h"

class Object;
class Function;
class Value {
public:
    enum class Type {
        INT,
        DOUBLE,
        BOOL,
        STRING,
        OBJECT,
        POINTER,
        FUNCTION,
        NONE
    };

    Value();
    Value(uint8_t* pointer);
    Value(int32_t intValue);
    Value(double doubleValue);
    Value(bool boolValue);
    Value(const std::string& strValue);
    Value(Object* objectValue);
    Value(Function* func);

    Type getType();

    bool asBool();

    int32_t asInt();

    double asDouble();

    std::string asString();

    Object* asObject();

    uint8_t* asPointer();

    Function* asFunction();


private:
    Type type;
    void* value;

    friend class VM;
};