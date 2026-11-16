Reached milestone: compiling code that consists of such statements as variable declarations, assignments, and print functions with integer and double literals(with a dot only yet), variable identifiers, and math sentences as expressions.

Reference program:

var a : Double = 5.5\
var b = 5\
a = 6.5\
print((a + 3.5) * b)\
var c = (a + 3.5) * b\
print(c)

**Current milestone:** 
Roughly the whole basic task. To add support of: 

- Int negative value

- String variables(meaning both using "" and """) declarations and assignments with escape characters required by the task. Expressions with + operator between strings

- Unit data type variables declaration

- Val declarations for all data types

- Functions declaration and definition (including main), returning value with and without return function

- Calling functions including all built-in ones (print, readLine, readInt, readDouble, toStr, toInt, strLength, subStr, orb, chr)

- Boolean expressions with <, <=, >, >=, ==, !=

- If else

- While

- Comments, both types 

- Source code import ifj26.* header processing

- Int all forms of literals required by the task

- Double all forms of literals required by the task


Reference program:

import ifj26.*

def factorial(n: Int): Int = \
&emsp;var result = 1\
&emsp;var i: Int = n\
&emsp;while i > 1 do \
&emsp;&emsp;result = result * i\
&emsp;&emsp;i = i - 1\
&emsp;return(result)

@main def runFoo(): Int =\
&emsp;val n = readInt()\
&emsp;var result = 0\
&emsp;result = factorial(n)\
&emsp;print(result)\
&emsp;print("\n")




