#pragma once

#include "common.h"
#include "values/value.h"

class Value;
typedef Value*(*NativeFunction)(std::vector<Value*>);

class Function {
public:
    Function();
    Function(const std::string& name, uint8_t* start, size_t length, bool isNative = false);
    Function(std::string name, NativeFunction nativeFunc);

    std::vector<std::string> parameters;

    std::string getName();
    uint8_t* getStart();
    size_t getLength();

    bool isNativeFunction() const;
    Value* callNative(std::vector<Value*> args);

private:
    std::string name;
    uint8_t* start;
    size_t length;

    bool isNative;
    bool isPublic;
    bool isStatic;

    NativeFunction nativeFunc;
};