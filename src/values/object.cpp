#include "values/object.h"

Object::Object() {}

bool Object::hasField(const std::string& name) {
    return fields.find(name) != fields.end();
}

Value* Object::getField(const std::string& name) {
    auto it = fields.find(name);
    if (it == fields.end()) {
        if (classInfo->staticFields.find(name) != classInfo->staticFields.end()) {
            return classInfo->staticFields[name];
        }
        throw std::runtime_error("Field not found: " + name);
    }
    return it->second;
}

void Object::setField(const std::string& name, Value* value) {
    fields[name] = value;
}

bool Object::hasMethod(const std::string& name) {
    return methods.find(name) != methods.end();
}

Function* Object::getMethod(const std::string& name) {
    auto it = methods.find(name);
    if (it == methods.end()) {
        if (classInfo->staticMethods.find(name) != classInfo->staticMethods.end()) {
            return classInfo->staticMethods[name];
        }
        throw std::runtime_error("Method not found: " + name);
    }
    return it->second;
}

void Object::setMethod(const std::string& name, Function* func) {
    methods[name] = func;
}