BALC is a terminal-based compiler for the BAL language.
It stands for Barely A Language Compiler, since the language itself is extremely simplistic.
An example BAL program exists at /src/resources/bal/test.bal.

Apologies for the lack of comments in some areas of the code. If it looks rushed, it's probably because it was.

The only data types supported at the moment are integers and booleans.

# Comments look like this.

the list of keywords is:
int while if else elif true false end

True and false are macros for one and zero, respectively.
End serves a similar purpose to how it is used in Lua, acting as the end of a scope.

A loop will be written as:

while expression; #the expression will be treated as a boolean.

    # do something

end;

an if-else statement will be written as:

if expression;  #same as above, expression is treated as a boolean.

    # do something

else;

    # do something else

end;


The list of integer-based operators is:
+ - * / %

The list of boolean-based operators is:
! && || == < >

Any number can be treated as a boolean, with any non-zero value being true.
However, reassigning an integer to a boolean value(assigning it with a boolean operator) will change the value to 1, and likewise for false.

This is how the workflow looks:

1. Write your program in the BAL language.

2. Run BALC, and it will ask for input and output files. At the moment, header files are not supported.

3. Compile the NASM code with your preferred assembler.

4. Run the compiled program.