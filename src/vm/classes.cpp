#include "vm/classes.h"

Class::Class(const std::string& name, Class* superClass) 
    : name(name), superClass(superClass) {
    superclassName = superClass ? superClass->name : "";
}

std::string Class::getName() {
    return name;
}

Class* Class::getSuperClass() {
    return superClass;
}

void Class::addStaticField(const std::string& name, Value* value) {
    staticFields[name] = value;
}

void Class::addStaticMethod(const std::string& name, Function* function) {
    staticMethods[name] = function;
}

void Class::addInstanceField(const std::string& name, Value* value) {
    instanceFields[name] = value;
}

void Class::addInstanceMethod(const std::string& name, Function* function) {
    instanceMethods[name] = function;
}

Object* Class::createInstance() {
    Object* instance = new Object();
    instance->classInfo = this;
    instance->fields = instanceFields;
    instance->methods = instanceMethods;
    return instance;
}