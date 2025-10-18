#include "values/functions.h"

Function::Function() 
    : name(""), start(nullptr), length(0), isNative(false), isPublic(true), isStatic(false), nativeFunc(nullptr) {}

Function::Function(const std::string& name, uint8_t* start, size_t length, bool isNative)
    : name(name), start(start), length(length), isNative(isNative), isPublic(true), isStatic(false), nativeFunc(nullptr) {}

Function::Function(std::string name, NativeFunction nativeFunc)
    : name(name), start(nullptr), length(0), isNative(true), isPublic(true), isStatic(false), nativeFunc(nativeFunc) {}

std::string Function::getName() {
    return name;
}

uint8_t* Function::getStart() {
    return start;
}

size_t Function::getLength() {
    return length;
}

bool Function::isNativeFunction() const {
    return isNative;
}

Value* Function::callNative(std::vector<Value*> args) {
    if (!isNative || nativeFunc == nullptr) {
        throw std::runtime_error("Function is not native or native function pointer is null");
    }
    return nativeFunc(args);
}