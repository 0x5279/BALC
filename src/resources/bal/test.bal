#
#   This is an example file for both testing and documentation of the BAL language and the BALC compiler.
#

int x; # all variables must be declared like this, declaration and assignment are separate.
x = 10;

int i; # however, you can simply declare something like this, as they default to 0.

while (i < 10); # this is how a for loop is written as a while loop. The parentheses are optional, but recommended.

    int j; # variables declared within a scope are local to that scope.
    j = i;

    if (i%2 == 0); # this is how a if statement is written.

        write(j); # again, parentheses are optional, but recommended. The parser recognizes the expression all the same.

    else;

        j = 0 - 1;
        write(j); # negative numbers have to be formatted like this for the moment.

    end;

    i = i + 1;
end;    # all scopes must be closed with an end; statement.

int j; # you can declare variables with the same name, as long as they are not accessible at the same time.
j = 10;

write(j);

if (false); # at the moment, there aren't any control keywords. A while true loop will always run forever.
    while (true);
    end;
end;

# if declared within a scope, the memory will be freed automatically.
# reaching the end of a program will automatically exit the program with a return code of 0.