# Shmorth Word Reference

Complete reference of all built-in words across the core VM and optional C modules. Words marked **IMM** have the `F_IMM` flag and execute during compilation.

Total words documented: **222**.


## Core (`shm_core`) — section `shm_core`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `EXIT` | ( -- ) Return from word |  |
| `DUP` | ( x -- x x ) Duplicate top of stack |  |
| `DROP` | ( x -- ) Discard top of stack |  |
| `SWAP` | ( x y -- y x ) Swap top two items |  |
| `OVER` | ( x y -- x y x ) Copy second item to top |  |
| `ROT` | ( x y z -- y z x ) Rotate top three items |  |
| `-ROT` | ( x y z -- z x y ) Reverse rotate top three items |  |
| `NIP` | ( x y -- y ) Drop second item |  |
| `TUCK` | ( x y -- y x y ) Copy top under second |  |
| `?DUP` | ( x -- x x \| 0 ) Duplicate if non-zero |  |
| `PICK` | ( xn ... x0 n -- xn ... x0 xn ) Copy nth item |  |
| `ROLL` | ( xn ... x0 n -- xn-1 ... x0 xn ) Rotate nth item to top |  |
| `CLEAR` | ( ... -- ) Clear data stack |  |
| `2DUP` | ( a b -- a b a b ) Duplicate top two |  |
| `2DROP` | ( a b -- ) Drop top two |  |
| `2SWAP` | ( a b c d -- c d a b ) Swap top two pairs |  |
| `2OVER` | ( a b c d -- a b c d a b ) Copy second pair |  |
| `2ROT` | ( a b c d e f -- c d e f a b ) Rotate three pairs |  |
| `DEPTH` | ( -- n ) Stack depth |  |
| `>R` | ( x -- ) ( R: -- x ) Move to return stack |  |
| `R>` | ( -- x ) ( R: x -- ) Move from return stack |  |
| `R@` | ( -- x ) Copy top of return stack |  |
| `+` | ( a b -- a+b ) Add |  |
| `-` | ( a b -- a-b ) Subtract |  |
| `*` | ( a b -- a*b ) Multiply |  |
| `/` | ( a b -- a/b ) Divide |  |
| `MOD` | ( a b -- a%b ) Remainder |  |
| `/MOD` | ( a b -- rem quot ) Divide with remainder |  |
| `1+` | ( a -- a+1 ) Increment |  |
| `1-` | ( a -- a-1 ) Decrement |  |
| `2*` | ( a -- a*2 ) Multiply by 2 |  |
| `2/` | ( a -- a/2 ) Divide by 2 |  |
| `2+` | ( a -- a+2 ) Add 2 |  |
| `2-` | ( a -- a-2 ) Subtract 2 |  |
| `SHIFT` | ( a n -- a<<n\|a>>-n ) Signed shift |  |
| `0<>` | ( a -- flag ) Not equal to zero |  |
| `NOT` | ( a -- !a ) Logical NOT |  |
| `NEGATE` | ( a -- -a ) Negate |  |
| `ABS` | ( a -- \|a\| ) Absolute value |  |
| `MIN` | ( a b -- min ) Minimum |  |
| `MAX` | ( a b -- max ) Maximum |  |
| `AND` | ( a b -- a&b ) Bitwise AND |  |
| `OR` | ( a b -- a\|b ) Bitwise OR |  |
| `XOR` | ( a b -- a^b ) Bitwise XOR |  |
| `INVERT` | ( a -- ~a ) Bitwise NOT |  |
| `LSHIFT` | ( a n -- a<<n ) Left shift |  |
| `RSHIFT` | ( a n -- a>>n ) Right shift |  |
| `=` | ( a b -- flag ) Equal |  |
| `<>` | ( a b -- flag ) Not equal |  |
| `<` | ( a b -- flag ) Less than |  |
| `>` | ( a b -- flag ) Greater than |  |
| `<=` | ( a b -- flag ) Less or equal |  |
| `>=` | ( a b -- flag ) Greater or equal |  |
| `0=` | ( a -- flag ) Equal to zero |  |
| `0<` | ( a -- flag ) Less than zero |  |
| `0>` | ( a -- flag ) Greater than zero |  |
| `@` | ( addr -- x ) Fetch cell |  |
| `!` | ( x addr -- ) Store cell |  |
| `+!` | ( x addr -- ) Add x to cell at addr |  |
| `C@` | ( addr -- c ) Fetch byte |  |
| `C!` | ( c addr -- ) Store byte |  |
| `2@` | ( addr -- x2 x1 ) Fetch two cells |  |
| `2!` | ( x2 x1 addr -- ) Store two cells |  |
| `C,` | ( c -- ) Compile byte onto heap |  |
| `HERE` | ( -- addr ) Dictionary heap pointer |  |
| `ALLOT` | ( n -- ) Allocate n bytes on heap |  |
| `,` | ( x -- ) Compile cell onto heap |  |
| `:` | ( -- ) Begin colon definition |  |
| `;` | ( -- ) End colon definition | IMM |
| `IMMEDIATE` | ( -- ) Mark last word immediate |  |
| `CREATE` | ( -- ) Create dictionary entry |  |
| `VARIABLE` | ( -- ) Define a variable |  |
| `CONSTANT` | ( x -- ) Define a constant |  |
| `'` | ( -- xt ) Execution token of next word |  |
| `[']` | ( -- xt ) Compile execution token | IMM |
| `2VARIABLE` | ( -- ) Define a 2-cell variable |  |
| `2CONSTANT` | ( x2 x1 -- ) Define a 2-cell constant |  |
| `DOES>` | ( -- ) Set runtime action for CREATEd word | IMM |
| `>BODY` | ( xt -- addr ) Data field address of word |  |
| `>NAME` | ( xt -- cstr ) Name of word |  |
| `>DOC` | ( xt -- cstr ) Docstring of word |  |
| `>LINK` | ( xt -- next ) Next word in vocab |  |
| `>FLAGS` | ( xt -- addr ) Flags byte addr |  |
| `FIND` | ( cstr -- xt 1 \| xt -1 \| cstr 0 ) Find word |  |
| `FORGET` | ( -- ) Forget word and all newer words in current vocab |  |
| `[` | ( -- ) Enter interpret state | IMM |
| `]` | ( -- ) Enter compile state |  |
| `STATE` | ( -- addr ) Compilation state variable |  |
| `LITERAL` | ( x -- ) Compile literal | IMM |
| `COMPILE` | ( -- ) Compile next word at runtime | IMM |
| `[COMPILE]` | ( -- ) Compile immediate word | IMM |
| `EXECUTE` | ( xt -- ) Execute token |  |
| `IF` | ( flag -- ) Conditional branch | IMM |
| `ELSE` | ( -- ) Alternate branch | IMM |
| `THEN` | ( -- ) End IF | IMM |
| `BEGIN` | ( -- ) Begin loop | IMM |
| `UNTIL` | ( flag -- ) Loop until true | IMM |
| `AGAIN` | ( -- ) Infinite loop | IMM |
| `WHILE` | ( flag -- ) Loop while true | IMM |
| `REPEAT` | ( -- ) End BEGIN/WHILE | IMM |
| `DO` | ( limit start -- ) Begin counted loop | IMM |
| `?DO` | ( limit start -- ) Begin counted loop if limit != start | IMM |
| `LOOP` | ( -- ) End DO/LOOP | IMM |
| `+LOOP` | ( n -- ) End DO/+LOOP with step n | IMM |
| `I` | ( -- n ) Innermost loop index |  |
| `J` | ( -- n ) Outer loop index |  |
| `LEAVE` | ( -- ) Exit DO loop immediately |  |
| `ABORT` | ( ... -- ) Clear stack and abort |  |
| `ABORT"` | ( flag -- ) Abort with message if flag is true | IMM |
| `QUIT` | ( -- ) Reset return stack and interpret state |  |
| `(` | ( -- ) Inline comment | IMM |
| `\` | ( -- ) Line comment | IMM |
| `VOCABULARY` | ( -- ) Create a new vocabulary |  |
| `DEFINITIONS` | ( -- ) Set current vocab to top of search order |  |
| `ONLY` | ( -- ) Reset search order to FORTH |  |
| `ALSO` | ( -- ) Duplicate top of search order |  |
| `PREVIOUS` | ( -- ) Drop top of search order |  |
| `ORDER` | ( -- ) Print vocabulary search order |  |
| `DOC"` | ( -- ) Attach docstring to last word | IMM |
| `HELP` | ( -- ) Show docstring for next word |  |
| `WORDS` | ( -- ) List words in search order |  |
| `TRACE` | ( flag -- ) Enable/disable execution trace |  |
| `WALKBACK` | ( flag -- ) Enable/disable error walkback |  |
| `BASE` | ( -- addr ) Number base variable |  |
| `HEX` | ( -- ) Set base to 16 |  |
| `DECIMAL` | ( -- ) Set base to 10 |  |
| `EVALUATE` | ( cstr -- ) Evaluate C string |  |
| `BYE` | ( -- ) Exit shmorth |  |

## `array.c` — section `shm_array`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `ALLOC` | ( bytes -- ptr ) Allocate memory |  |
| `FREE` | ( ptr -- ) Free allocated memory |  |
| `RESIZE` | ( ptr bytes -- newptr ) Reallocate memory |  |
| `FILL` | ( addr n byte -- ) Fill n bytes with byte |  |
| `CMOVE` | ( src dst n -- ) Copy n bytes |  |
| `CELLS` | ( n -- bytes ) Convert cell count to bytes |  |
| `[]` | ( base idx -- addr ) Index into cell array |  |

## `conio.c` — section `shm_conio`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `.` | ( x -- ) Print integer |  |
| `EMIT` | ( c -- ) Print character |  |
| `CR` | ( -- ) Print newline |  |
| `SPACE` | ( -- ) Print space |  |
| `SPACES` | ( n -- ) Print n spaces |  |
| `TYPE` | ( addr len -- ) Print string |  |
| `.S` | ( -- ) Print stack non-destructively |  |
| `KEY` | ( -- c ) Read a character from stdin |  |
| `."` | ( -- ) Print inline string | IMM |

## `debug.c` — section `shm_debug`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `WORDSUSED` | ( -- ) List words that have been executed |  |
| `WORDSUNUSED` | ( -- ) List words that have not been executed |  |
| `MEMSTAT` | ( -- ) Print stack, return stack, and heap usage |  |

## `fileio.c` — section `shm_fileio`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `INCLUDE` | ( -- ) Load and evaluate file |  |
| `R/O` | ( -- mode ) Read-only file mode |  |
| `W/O` | ( -- mode ) Write-only file mode |  |
| `R/W` | ( -- mode ) Read-write file mode |  |
| `FOPEN` | ( cstr mode -- fp\|0 ) Open file |  |
| `FCLOSE` | ( fp -- ) Close file |  |
| `FREAD` | ( buf n fp -- actual ) Read n bytes from file |  |
| `FWRITE` | ( buf n fp -- actual ) Write n bytes to file |  |
| `FGETS` | ( buf max fp -- flag ) Read line from file |  |
| `FPUTS` | ( cstr fp -- ) Write C string to file |  |
| `FSEEK` | ( off whence fp -- rc ) Seek in file |  |
| `FTELL` | ( fp -- pos ) Current file position |  |
| `FGETC` | ( fp -- c ) Read char from file |  |
| `FPUTC` | ( c fp -- rc ) Write char to file |  |
| `FDELETE` | ( cstr -- rc ) Delete file |  |

## `float.c` — section `shm_float`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `F+` | ( a b -- a+b ) Float add |  |
| `F-` | ( a b -- a-b ) Float subtract |  |
| `F*` | ( a b -- a*b ) Float multiply |  |
| `F/` | ( a b -- a/b ) Float divide |  |
| `FNEGATE` | ( a -- -a ) Float negate |  |
| `FABS` | ( a -- \|a\| ) Float abs |  |
| `F.` | ( a -- ) Print float |  |
| `F=` | ( a b -- flag ) Float equal |  |
| `F<` | ( a b -- flag ) Float less than |  |
| `F>` | ( a b -- flag ) Float greater |  |
| `S>F` | ( n -- r ) Int to float |  |
| `F>S` | ( r -- n ) Float to int |  |
| `FSQRT` | ( a -- sqrt(a) ) Square root |  |
| `FSIN` | ( a -- sin(a) ) Sine |  |
| `FCOS` | ( a -- cos(a) ) Cosine |  |
| `FPOW` | ( a b -- a^b ) Power |  |
| `FTAN` | ( a -- tan(a) ) Tangent |  |
| `FASIN` | ( a -- asin(a) ) Arcsine |  |
| `FACOS` | ( a -- acos(a) ) Arccosine |  |
| `FATAN` | ( a -- atan(a) ) Arctangent |  |
| `FATAN2` | ( y x -- atan2(y,x) ) 2-arg arctangent |  |
| `FEXP` | ( a -- e^a ) Exponential |  |
| `FLOG` | ( a -- ln(a) ) Natural logarithm |  |
| `F<=` | ( a b -- flag ) Float less or equal |  |
| `F>=` | ( a b -- flag ) Float greater or equal |  |
| `F<>` | ( a b -- flag ) Float not equal |  |
| `FMIN` | ( a b -- min ) Float minimum |  |
| `FMAX` | ( a b -- max ) Float maximum |  |
| `FDUP` | ( r -- r r ) Duplicate float |  |
| `FSWAP` | ( r1 r2 -- r2 r1 ) Swap floats |  |
| `F@` | ( addr -- r ) Fetch float |  |
| `F!` | ( r addr -- ) Store float |  |
| `SIN` | ( a -- sin(a) ) Alias for FSIN |  |
| `COS` | ( a -- cos(a) ) Alias for FCOS |  |
| `TAN` | ( a -- tan(a) ) Alias for FTAN |  |
| `SQRT` | ( a -- sqrt(a) ) Alias for FSQRT |  |
| `POW` | ( a b -- a^b ) Alias for FPOW |  |
| `EXP` | ( a -- e^a ) Alias for FEXP |  |
| `LOG` | ( a -- ln(a) ) Alias for FLOG |  |

## `string.c` — section `shm_string`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `S"` | ( -- cstr ) Inline C string literal | IMM |
| `STRLEN` | ( cstr -- n ) String length |  |
| `STRCMP` | ( s1 s2 -- n ) Compare strings |  |
| `STRCPY` | ( dst src -- dst ) Copy string |  |
| `STRCAT` | ( dst src -- dst ) Concatenate string |  |
| `STRFIND` | ( hay needle -- ptr\|0 ) Find substring |  |
| `STRDUP` | ( cstr -- copy ) Duplicate string on heap |  |
| `STR>NUM` | ( cstr -- n flag ) Parse integer from string |  |
| `SUBSTR` | ( src start len dst -- dst ) Extract substring |  |
| `STRCHAR` | ( cstr ch -- ptr\|0 ) Find char in string |  |
| `STRFORM` | ( n fmt dst -- dst ) Format int into dst |  |
| `FSTRFORM` | ( r fmt dst -- dst ) Format float into dst |  |
| `STRREAL` | ( cstr -- r flag ) Parse float from string |  |
| `S!` | ( dst src -- dst ) Alias for STRCPY |  |
| `S+` | ( dst src -- dst ) Alias for STRCAT |  |
| `COMPARE` | ( s1 s2 -- n ) Alias for STRCMP |  |
| `STRINT` | ( cstr -- n flag ) Alias for STR>NUM |  |

## `system.c` — section `shm_system`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `SYSTEM` | ( cstr -- rc ) Execute shell command |  |
| `GETENV` | ( cstr -- val\|0 ) Get environment variable |  |
| `TIME` | ( -- sec ) Current Unix timestamp |  |
| `CLOCK` | ( -- ticks ) Processor time in clock ticks |  |
