#pragma once

#include "common.h"

/**
 * 776562730001             - HEADER (6 bytes)
 * 01 00000002              - SECTION 'Constant Pool'   (Type: 1 Byte, Size: 4 bytes)
 * 01 00000001              - Constant '1'              (Type: 1 Byte, Value: 1 - 8 Bytes) - Index 0
 * 01 00000002              - Constant '2'              (Type: 1 Byte, Value: 1 - 8 Bytes) - Index 1
 * 04 00000005 48656c6c6f   - Constant 'Hello'          (Type: 1 Byte, Length: 4 Bytes, Value: Any) - Index 2
 * 
 * 02                       - SECTION 'Class'           (1 Byte)
 * 00000000                 - Access Flags              (4 bytes)
 * 06 416E696D616C          - Name 'Animal'             (Size: 1 Byte, Value: Any)
 * 00 00000000              - Superclass                (Size: 1 Byte, Value: Any)
 * 
 * 03                       - SECTION 'Property'        (1 Byte)
 * 00000000                 - Access Flags              (4 bytes)
 * 04 6e616d65              - Name 'name'               (Size: 1 Byte, Value: Any)
 * 
 * 04                       - SECTION 'Method'          (1 Byte)
 * 00000000                 - Access Flags              (4 bytes)
 * 07 6765744e616d65        - Name 'getName'            (Size: 1 Byte, Value: Any)
 * 02
 * 05 03030303 
 * 0000000000000010         - Code Length               (8 bytes)
 * CODE
 * 05                       - SECTION 'Function'        (1 Byte)
 * 00000000                 - Access Flags              (4 bytes)
 * 0A 6d61696e              - Name 'main'               (Size: 1 Byte, Value: Any)
 * 02
 * 04 61726763              - Parameter 'argc'          (Size: 1 Byte, Value: Any)
 * 04 61726776              - Parameter 'argv'          (Size: 1 Byte, Value: Any)
 * 0000000000000020         - Code Length               (8 bytes)
 * CODE
 * FF                       - END (1 Byte)
 */

struct Header {
    uint8_t magic[4];

    struct Version {
        uint8_t major;
        uint8_t minor;
    } version;
};

enum class SectionType : uint8_t {
    CONSTANT_POOL = 0x01,
    CLASS         = 0x02,
    PROPERTY      = 0x03,
    METHOD        = 0x04,
    FUNCTION      = 0x05,
    END           = 0xFF,
};

enum class AccessFlag : uint32_t {
    NONE      = 0x0000,
    PUBLIC    = 0x0001,
    PRIVATE   = 0x0002,
    PROTECTED = 0x0004,
    STATIC    = 0x0008,
    FINAL     = 0x0010,
    ABSTRACT  = 0x0400,

    PUBLIC_STATIC = 0x0001 | 0x0008,
    PRIVATE_STATIC = 0x0002 | 0x0008,
    PROTECTED_STATIC = 0x0004 | 0x0008,

    PUBLIC_FINAL = 0x0001 | 0x0010,
    PRIVATE_FINAL = 0x0002 | 0x0010,
    PROTECTED_FINAL = 0x0004 | 0x0010,
    
    PUBLIC_STATIC_FINAL = 0x0001 | 0x0008 | 0x0010,
    PRIVATE_STATIC_FINAL = 0x0002 | 0x0008 | 0x0010,
    PROTECTED_STATIC_FINAL = 0x0004 | 0x0008 | 0x0010,
};

enum class Instruction : uint8_t {
    NOP, HALT,

    LOAD_CONST, LOAD_VAR, STORE_VAR, LOAD_FIELD, STORE_FIELD,
    NEW,
    
    ADD, SUB, MUL, DIV,
    AND, OR, NOT,
    LT, GT, EQ, NEQ, LTE, GTE,

    POP, SWAP, DUP,

    JMP, JZ, JNZ,
    CALL, CALL_METHOD, RET,
};