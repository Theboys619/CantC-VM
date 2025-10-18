#pragma once

#include "values/value.h"
#include "values/functions.h"
#include "vm/classes.h"

class Value;
class Class;
class Function;
class Object {
public:
    Object();

    void setField(const std::string& name, Value* value);
    Value* getField(const std::string& name);
    bool hasField(const std::string& name);

    void setMethod(const std::string& name, Function* func);
    Function* getMethod(const std::string& name);
    bool hasMethod(const std::string& name);
private:
    std::unordered_map<std::string, Value*> fields;
    std::unordered_map<std::string, Function*> methods;
    Class* classInfo;

    friend class Class;
};