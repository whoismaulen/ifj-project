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

- Int negative values

- String variables(meaning both using "" and ''') declarations and assignments with escape characters required by the task. Expressions with + operator between strings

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

def add(x: Int, y: Int): Int =\
&emsp;return x + y

def twice(x: Int): Int =\
&emsp;return add(x, x)

@main def main(): Unit =\
&emsp;val greeting: String = "hello\n"\
&emsp;print(greeting)\
&emsp;val start: Int = twice(3)\
&emsp;var total: Int = start\
&emsp;var i: Int = 0

&emsp;while i < 3 do\
&emsp;&emsp;total = add(total, i)\
&emsp;&emsp;i = i + 1

&emsp;if total >= 10 then\
&emsp;&emsp;total = total - 1\
&emsp;else\
&emsp;&emsp;total = total + 1

&emsp;print(total)






