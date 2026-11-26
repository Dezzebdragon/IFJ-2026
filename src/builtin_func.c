/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Adam Krčmář (xkrcmaa00)
*/

#include "codegen.h"
 #include "stdio.h"

/** 
 * AI - Generated
 * Model: Claude
 * Prompt:
 * generate short comments 
 */

 void generate_builtin_func(used_builtin_t used) {
    printf("# builtin functions\n\n");

    /* readLine(): String -- EOF -> "" */
    if(used[0])
        printf("LABEL readLine\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@result\n"
            "READ LF@result string\n"
            "JUMPIFNEQ $readLine$ok LF@result nil@nil\n"
            "MOVE LF@result string@\n"
            "LABEL $readLine$ok\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* readInt(): Int -- bad input / EOF -> 0 */
    if(used[1])
        printf("LABEL readInt\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@result\n"
            "READ LF@result int\n"
            "JUMPIFNEQ $readInt$ok LF@result nil@nil\n"
            "MOVE LF@result int@0\n"
            "LABEL $readInt$ok\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* readDouble(): Double -- bad input / EOF -> 0.0 */
    if(used[2])
        printf("LABEL readDouble\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@result\n"
            "READ LF@result float\n"
            "JUMPIFNEQ $readDouble$ok LF@result nil@nil\n"
            "MOVE LF@result float@0x0p+0\n"
            "LABEL $readDouble$ok\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* readBoolean(): Boolean -- bad input / EOF -> false */
    if(used[3])
        printf("LABEL readBoolean\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@result\n"
            "READ LF@result bool\n"
            "JUMPIFNEQ $readBoolean$ok LF@result nil@nil\n"
            "MOVE LF@result bool@false\n"
            "LABEL $readBoolean$ok\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* print(value: Any): Unit -- nil is printed as "()" */
    if(used[4])
        printf("LABEL print\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@value\n"
            "DEFVAR LF@type\n"
            "POPS LF@value\n"
            "TYPE LF@type LF@value\n"
            "JUMPIFNEQ $print$value LF@type string@nil\n"
            "WRITE string@()\n"
            "JUMP $print$end\n"
            "LABEL $print$value\n"
            "WRITE LF@value\n"
            "LABEL $print$end\n"
            "POPFRAME\n"
            //"PUSHS nil@nil\n"
            "RETURN\n\n");

    /* toStr(value: Any): String */
    if(used[5])
        printf("LABEL toStr\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@value\n"
            "DEFVAR LF@type\n"
            "DEFVAR LF@result\n"
            "POPS LF@value\n"
            "TYPE LF@type LF@value\n"
            "JUMPIFEQ $toStr$int LF@type string@int\n"
            "JUMPIFEQ $toStr$float LF@type string@float\n"
            "JUMPIFEQ $toStr$bool LF@type string@bool\n"
            "JUMPIFEQ $toStr$nil LF@type string@nil\n"
            "MOVE LF@result LF@value\n"                  /* already a string */
            "JUMP $toStr$end\n"
            "LABEL $toStr$int\n"
            "INT2STR LF@result LF@value\n"
            "JUMP $toStr$end\n"
            "LABEL $toStr$float\n"
            "FLOAT2STR LF@result LF@value\n"
            "JUMP $toStr$end\n"
            "LABEL $toStr$bool\n"
            "MOVE LF@result string@false\n"
            "JUMPIFNEQ $toStr$end LF@value bool@true\n"
            "MOVE LF@result string@true\n"
            "JUMP $toStr$end\n"
            "LABEL $toStr$nil\n"
            "MOVE LF@result string@()\n"
            "LABEL $toStr$end\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* toInt(value: Double): Int */
    if(used[6])
        printf("LABEL toInt\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@value\n"
            "DEFVAR LF@result\n"
            "POPS LF@value\n"
            "FLOAT2INT LF@result LF@value\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* strLength(value: String): Int */
    if(used[7])
        printf("LABEL strLength\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@value\n"
            "DEFVAR LF@result\n"
            "POPS LF@value\n"
            "STRLEN LF@result LF@value\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* subStr(value: String, start: Int, end: Int): String -- error 40 */
    if(used[8])
        printf("LABEL subStr\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@value\n"
            "DEFVAR LF@start\n"
            "DEFVAR LF@end\n"
            "DEFVAR LF@length\n"
            "DEFVAR LF@index\n"
            "DEFVAR LF@condition\n"
            "DEFVAR LF@char\n"
            "DEFVAR LF@result\n"
            "POPS LF@end\n"
            "POPS LF@start\n"
            "POPS LF@value\n"
            "STRLEN LF@length LF@value\n"
            "LT LF@condition LF@start int@0\n"                  /* start < 0 */
            "JUMPIFEQ $subStr$err LF@condition bool@true\n"
            "LT LF@condition LF@end int@0\n"                    /* end < 0 */
            "JUMPIFEQ $subStr$err LF@condition bool@true\n"
            "GT LF@condition LF@start LF@end\n"                 /* start > end */
            "JUMPIFEQ $subStr$err LF@condition bool@true\n"
            "LT LF@condition LF@start LF@length\n"              /* start >= length */
            "JUMPIFEQ $subStr$err LF@condition bool@false\n"
            "GT LF@condition LF@end LF@length\n"                /* end > length */
            "JUMPIFEQ $subStr$err LF@condition bool@true\n"
            "MOVE LF@result string@\n"
            "MOVE LF@index LF@start\n"
            "LABEL $subStr$loop\n"
            "JUMPIFEQ $subStr$done LF@index LF@end\n"
            "GETCHAR LF@char LF@value LF@index\n"
            "CONCAT LF@result LF@result LF@char\n"
            "ADD LF@index LF@index int@1\n"
            "JUMP $subStr$loop\n"
            "LABEL $subStr$done\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n"
            "LABEL $subStr$err\n"
            "EXIT int@40\n\n");

    /* ord(value: String, index: Int): Int -- -1 on empty / out of range */
    if(used[9])
        printf("LABEL ord\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@value\n"
            "DEFVAR LF@index\n"
            "DEFVAR LF@length\n"
            "DEFVAR LF@condition\n"
            "DEFVAR LF@result\n"
            "POPS LF@index\n"
            "POPS LF@value\n"
            "STRLEN LF@length LF@value\n"
            "LT LF@condition LF@index int@0\n"
            "JUMPIFEQ $ord$bad LF@condition bool@true\n"
            "LT LF@condition LF@index LF@length\n"              /* index >= length, also empty string */
            "JUMPIFEQ $ord$bad LF@condition bool@false\n"
            "STRI2INT LF@result LF@value LF@index\n"
            "JUMP $ord$end\n"
            "LABEL $ord$bad\n"
            "MOVE LF@result int@-1\n"
            "LABEL $ord$end\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* chr(code: Int): String -- outside 0..127 the interpreter exits with 58 */
    if(used[10])
        printf("LABEL chr\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@code\n"
            "DEFVAR LF@result\n"
            "POPS LF@code\n"
            "INT2CHAR LF@result LF@code\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* readIntMaybe(): Int | Unit -- bad input / EOF -> nil (Unit) */
    if(used[11])
        printf("LABEL readIntMaybe\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@result\n"
            "READ LF@result int\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");

    /* readDoubleMaybe(): Double | Unit -- bad input / EOF -> nil (Unit) */
    if(used[12])
        printf("LABEL readDoubleMaybe\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@result\n"
            "READ LF@result float\n"
            "PUSHS LF@result\n"
            "POPFRAME\n"
            "RETURN\n\n");
}