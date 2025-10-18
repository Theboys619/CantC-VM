#include "values/value.h"

Value::Value() : type(Type::NONE), value(nullptr) {}
Value::Value(int32_t intValue) : type(Type::INT) {
    value = new int32_t(intValue);
}
Value::Value(double doubleValue) : type(Type::DOUBLE) {
    value = new double(doubleValue);
}
Value::Value(const std::string& strValue) : type(Type::STRING) {
    value = new std::string(strValue);
}

Value::Type Value::getType() {
    return type;
}

int32_t Value::asInt() {
    if (type != Type::INT) {
        throw std::runtime_error("Value is not an integer");
    }
    return *(static_cast<int32_t*>(value));
}

double Value::asDouble() {
    if (type != Type::DOUBLE) {
        throw std::runtime_error("Value is not a double");
    }
    return *(static_cast<double*>(value));
}

std::string Value::asString() {
    if (type != Type::STRING) {
        throw std::runtime_error("Value is not a string");
    }
    return *(static_cast<std::string*>(value));
}

Object* Value::asObject() {
    if (type != Type::OBJECT) {
        throw std::runtime_error("Value is not an object");
    }
    return static_cast<Object*>(value);
}

bool Value::asBool() {
    if (type != Type::BOOL) {
        throw std::runtime_error("Value is not a boolean");
    }
    return *(static_cast<bool*>(value));
}

uint8_t* Value::asPointer() {
    if (type != Type::POINTER) {
        throw std::runtime_error("Value is not a pointer");
    }
    return static_cast<uint8_t*>(value);
}

Function* Value::asFunction() {
    if (type != Type::FUNCTION) {
        throw std::runtime_error("Value is not a function");
    }
    return static_cast<Function*>(value);
}

Value::Value(Function* func) : type(Type::FUNCTION) {
    value = func;
}
Value::Value(Object* objectValue) : type(Type::OBJECT) {
    value = objectValue;
}
Value::Value(bool boolValue) : type(Type::BOOL) {
    value = new bool(boolValue);
}

Value::Value(uint8_t* pointer) : type(Type::POINTER) {
    value = pointer;
}