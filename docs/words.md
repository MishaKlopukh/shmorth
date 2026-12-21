# Shmorth Word Reference

Generated automatically from the live dictionary by `scripts/gendocs.sth`.

Total words documented: **304**.

## Core (`FORTH`)

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `DOCGEN` | (no documentation) |  |
| `HTTP` | (no documentation) |  |
| `JSON` | (no documentation) |  |
| `DL` | (no documentation) |  |
| `NET` | (no documentation) |  |
| `REGEX` | (no documentation) |  |
| `RAND` | (no documentation) |  |
| `TIMER` | (no documentation) |  |
| `DECOMP` | (no documentation) |  |
| `ASYNC` | (no documentation) |  |
| `THREADS` | (no documentation) |  |
| `BLOCK` | (no documentation) |  |
| `DEBUG` | (no documentation) |  |
| `SYSTEM` | (no documentation) |  |
| `ARRAY` | (no documentation) |  |
| `STRING` | (no documentation) |  |
| `FLOAT` | (no documentation) |  |
| `FILEIO` | (no documentation) |  |
| `CONIO` | (no documentation) |  |
| `BYE` | ( -- ) Exit shmorth |  |
| `>IN` | ( -- addr ) Address of input stream pointer |  |
| `[CHAR]` | ( "name" -- ) Compile ASCII code of first char of next token | IMM |
| `CHAR` | ( "name" -- c ) Push ASCII code of first char of next token |  |
| `PARSE` | ( char -- cstr ) Scan input up to delimiter char |  |
| `PARSE-NAME` | ( -- cstr \| 0 ) Parse next whitespace-delimited token |  |
| `EVALUATE` | ( cstr -- ) Evaluate C string |  |
| `DECIMAL` | ( -- ) Set base to 10 |  |
| `HEX` | ( -- ) Set base to 16 |  |
| `BASE` | ( -- addr ) Number base variable |  |
| `WALKBACK` | ( flag -- ) Enable/disable error walkback |  |
| `TRACE` | ( flag -- ) Enable/disable execution trace |  |
| `WORDS` | ( -- ) List words in search order |  |
| `HELP` | ( "name" -- ) Show docstring for next word |  |
| `DOC"` | ( "ccc<quote>" -- ) Attach docstring to last word | IMM |
| `ORDER` | ( -- ) Print vocabulary search order |  |
| `PREVIOUS` | ( -- ) Drop top of search order |  |
| `ALSO` | ( -- ) Duplicate top of search order |  |
| `ONLY` | ( -- ) Reset search order to FORTH |  |
| `DEFINITIONS` | ( -- ) Set current vocab to top of search order |  |
| `VOCABULARY` | ( "name" -- ) Create a new vocabulary |  |
| `\` | ( "ccc<eol>" -- ) Line comment | IMM |
| `(` | ( "ccc<paren>" -- ) Inline comment | IMM |
| `QUIT` | ( -- ) Reset return stack and interpret state |  |
| `ABORT"` | ( flag "ccc<quote>" -- ) Abort with message if flag is true | IMM |
| `ABORT` | ( ... -- ) Clear stack and abort |  |
| `LEAVE` | ( -- ) Exit DO loop immediately |  |
| `J` | ( -- n ) Outer loop index |  |
| `I` | ( -- n ) Innermost loop index |  |
| `+LOOP` | ( n -- ) End DO/+LOOP with step n | IMM |
| `LOOP` | ( -- ) End DO/LOOP | IMM |
| `?DO` | ( limit start -- ) Begin counted loop if limit != start | IMM |
| `DO` | ( limit start -- ) Begin counted loop | IMM |
| `REPEAT` | ( -- ) End BEGIN/WHILE | IMM |
| `WHILE` | ( flag -- ) Loop while true | IMM |
| `AGAIN` | ( -- ) Infinite loop | IMM |
| `UNTIL` | ( flag -- ) Loop until true | IMM |
| `BEGIN` | ( -- ) Begin loop | IMM |
| `THEN` | ( -- ) End IF | IMM |
| `ELSE` | ( -- ) Alternate branch | IMM |
| `IF` | ( flag -- ) Conditional branch | IMM |
| `EXECUTE` | ( xt -- ) Execute token |  |
| `[COMPILE]` | ( "name" -- ) Compile immediate word | IMM |
| `COMPILE` | ( "name" -- ) Compile next word at runtime | IMM |
| `LITERAL` | ( x -- ) Compile literal | IMM |
| `STATE` | ( -- addr ) Compilation state variable |  |
| `]` | ( -- ) Enter compile state |  |
| `[` | ( -- ) Enter interpret state | IMM |
| `FORGET` | ( -- ) Forget word and all newer words in current vocab |  |
| `FIND` | ( cstr -- xt 1 \| xt -1 \| cstr 0 ) Find word |  |
| `LATEST` | ( -- xt ) Head word of top search-order vocab |  |
| `>FLAGS` | ( xt -- addr ) Flags byte addr |  |
| `>LINK` | ( xt -- next ) Next word in vocab |  |
| `>DOC` | ( xt -- cstr ) Docstring of word |  |
| `>NAME` | ( xt -- cstr ) Name of word |  |
| `>BODY` | ( xt -- addr ) Data field address of word |  |
| `DOES>` | ( -- ) Set runtime action for CREATEd word | IMM |
| `2CONSTANT` | ( x2 x1 "name" -- ) Define a 2-cell constant |  |
| `2VARIABLE` | ( "name" -- ) Define a 2-cell variable |  |
| `[']` | ( "name" -- xt ) Compile execution token | IMM |
| `'` | ( "name" -- xt ) Execution token of next word |  |
| `CONSTANT` | ( x "name" -- ) Define a constant |  |
| `VARIABLE` | ( "name" -- ) Define a variable |  |
| `CREATE` | ( "name" -- ) Create dictionary entry |  |
| `IMMEDIATE` | ( -- ) Mark last word immediate |  |
| `;` | ( -- ) End colon definition | IMM |
| `:NONAME` | ( -- xt ) Begin anonymous colon definition |  |
| `:` | ( "name" -- ) Begin colon definition |  |
| `,` | ( x -- ) Compile cell onto heap |  |
| `ALLOT` | ( n -- ) Allocate n bytes on heap |  |
| `HERE` | ( -- addr ) Dictionary heap pointer |  |
| `C,` | ( c -- ) Compile byte onto heap |  |
| `2!` | ( x2 x1 addr -- ) Store two cells |  |
| `2@` | ( addr -- x2 x1 ) Fetch two cells |  |
| `C!` | ( c addr -- ) Store byte |  |
| `C@` | ( addr -- c ) Fetch byte |  |
| `+!` | ( x addr -- ) Add x to cell at addr |  |
| `!` | ( x addr -- ) Store cell |  |
| `@` | ( addr -- x ) Fetch cell |  |
| `0>` | ( a -- flag ) Greater than zero |  |
| `0<` | ( a -- flag ) Less than zero |  |
| `0=` | ( a -- flag ) Equal to zero |  |
| `>=` | ( a b -- flag ) Greater or equal |  |
| `<=` | ( a b -- flag ) Less or equal |  |
| `>` | ( a b -- flag ) Greater than |  |
| `<` | ( a b -- flag ) Less than |  |
| `<>` | ( a b -- flag ) Not equal |  |
| `=` | ( a b -- flag ) Equal |  |
| `RSHIFT` | ( a n -- a>>n ) Right shift |  |
| `LSHIFT` | ( a n -- a<<n ) Left shift |  |
| `INVERT` | ( a -- ~a ) Bitwise NOT |  |
| `XOR` | ( a b -- a^b ) Bitwise XOR |  |
| `OR` | ( a b -- a\|b ) Bitwise OR |  |
| `AND` | ( a b -- a&b ) Bitwise AND |  |
| `MAX` | ( a b -- max ) Maximum |  |
| `MIN` | ( a b -- min ) Minimum |  |
| `ABS` | ( a -- \|a\| ) Absolute value |  |
| `NEGATE` | ( a -- -a ) Negate |  |
| `NOT` | ( a -- !a ) Logical NOT |  |
| `0<>` | ( a -- flag ) Not equal to zero |  |
| `SHIFT` | ( a n -- a<<n\|a>>-n ) Signed shift |  |
| `2-` | ( a -- a-2 ) Subtract 2 |  |
| `2+` | ( a -- a+2 ) Add 2 |  |
| `2/` | ( a -- a/2 ) Divide by 2 |  |
| `2*` | ( a -- a*2 ) Multiply by 2 |  |
| `1-` | ( a -- a-1 ) Decrement |  |
| `1+` | ( a -- a+1 ) Increment |  |
| `/MOD` | ( a b -- rem quot ) Divide with remainder |  |
| `MOD` | ( a b -- a%b ) Remainder |  |
| `/` | ( a b -- a/b ) Divide |  |
| `*` | ( a b -- a*b ) Multiply |  |
| `-` | ( a b -- a-b ) Subtract |  |
| `+` | ( a b -- a+b ) Add |  |
| `R@` | ( -- x ) Copy top of return stack |  |
| `R>` | ( -- x ) ( R: x -- ) Move from return stack |  |
| `>R` | ( x -- ) ( R: -- x ) Move to return stack |  |
| `DEPTH` | ( -- n ) Stack depth |  |
| `2ROT` | ( a b c d e f -- c d e f a b ) Rotate three pairs |  |
| `2OVER` | ( a b c d -- a b c d a b ) Copy second pair |  |
| `2SWAP` | ( a b c d -- c d a b ) Swap top two pairs |  |
| `2DROP` | ( a b -- ) Drop top two |  |
| `2DUP` | ( a b -- a b a b ) Duplicate top two |  |
| `CLEAR` | ( ... -- ) Clear data stack |  |
| `ROLL` | ( xn ... x0 n -- xn-1 ... x0 xn ) Rotate nth item to top |  |
| `PICK` | ( xn ... x0 n -- xn ... x0 xn ) Copy nth item |  |
| `?DUP` | ( x -- x x \| 0 ) Duplicate if non-zero |  |
| `TUCK` | ( x y -- y x y ) Copy top under second |  |
| `NIP` | ( x y -- y ) Drop second item |  |
| `-ROT` | ( x y z -- z x y ) Reverse rotate top three items |  |
| `ROT` | ( x y z -- y z x ) Rotate top three items |  |
| `OVER` | ( x y -- x y x ) Copy second item to top |  |
| `SWAP` | ( x y -- y x ) Swap top two items |  |
| `DROP` | ( x -- ) Discard top of stack |  |
| `DUP` | ( x -- x x ) Duplicate top of stack |  |
| `EXIT` | ( -- ) Return from word |  |

## `CONIO`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `."` | ( "ccc<quote>" -- ) Print inline string | IMM |
| `KEY` | ( -- c ) Read a character from stdin |  |
| `.S` | ( -- ) Print stack non-destructively |  |
| `TYPE` | ( cstr -- ) Print C string |  |
| `SPACES` | ( n -- ) Print n spaces |  |
| `SPACE` | ( -- ) Print space |  |
| `CR` | ( -- ) Print newline |  |
| `EMIT` | ( c -- ) Print character |  |
| `.` | ( x -- ) Print integer |  |

## `FILEIO`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `FDELETE` | ( cstr -- rc ) Delete file |  |
| `FPUTC` | ( c fp -- rc ) Write char to file |  |
| `FGETC` | ( fp -- c ) Read char from file |  |
| `FTELL` | ( fp -- pos ) Current file position |  |
| `FSEEK` | ( off whence fp -- rc ) Seek in file |  |
| `FPUTS` | ( cstr fp -- ) Write C string to file |  |
| `FGETS` | ( buf max fp -- flag ) Read line from file |  |
| `FWRITE` | ( buf n fp -- actual ) Write n bytes to file |  |
| `FREAD` | ( buf n fp -- actual ) Read n bytes from file |  |
| `FCLOSE` | ( fp -- ) Close file |  |
| `FOPEN` | ( cstr mode -- fp\|0 ) Open file |  |
| `R/W` | ( -- mode ) Read-write file mode |  |
| `W/O` | ( -- mode ) Write-only file mode |  |
| `R/O` | ( -- mode ) Read-only file mode |  |
| `INCLUDE` | ( "filename" -- ) Load and evaluate file |  |

## `FLOAT`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `LOG` | ( a -- ln(a) ) Alias for FLOG |  |
| `EXP` | ( a -- e^a ) Alias for FEXP |  |
| `POW` | ( a b -- a^b ) Alias for FPOW |  |
| `SQRT` | ( a -- sqrt(a) ) Alias for FSQRT |  |
| `TAN` | ( a -- tan(a) ) Alias for FTAN |  |
| `COS` | ( a -- cos(a) ) Alias for FCOS |  |
| `SIN` | ( a -- sin(a) ) Alias for FSIN |  |
| `F!` | ( r addr -- ) Store float |  |
| `F@` | ( addr -- r ) Fetch float |  |
| `FSWAP` | ( r1 r2 -- r2 r1 ) Swap floats |  |
| `FDUP` | ( r -- r r ) Duplicate float |  |
| `FMAX` | ( a b -- max ) Float maximum |  |
| `FMIN` | ( a b -- min ) Float minimum |  |
| `F<>` | ( a b -- flag ) Float not equal |  |
| `F>=` | ( a b -- flag ) Float greater or equal |  |
| `F<=` | ( a b -- flag ) Float less or equal |  |
| `FLOG` | ( a -- ln(a) ) Natural logarithm |  |
| `FEXP` | ( a -- e^a ) Exponential |  |
| `FATAN2` | ( y x -- atan2(y,x) ) 2-arg arctangent |  |
| `FATAN` | ( a -- atan(a) ) Arctangent |  |
| `FACOS` | ( a -- acos(a) ) Arccosine |  |
| `FASIN` | ( a -- asin(a) ) Arcsine |  |
| `FTAN` | ( a -- tan(a) ) Tangent |  |
| `FPOW` | ( a b -- a^b ) Power |  |
| `FCOS` | ( a -- cos(a) ) Cosine |  |
| `FSIN` | ( a -- sin(a) ) Sine |  |
| `FSQRT` | ( a -- sqrt(a) ) Square root |  |
| `F>S` | ( r -- n ) Float to int |  |
| `S>F` | ( n -- r ) Int to float |  |
| `F>` | ( a b -- flag ) Float greater |  |
| `F<` | ( a b -- flag ) Float less than |  |
| `F=` | ( a b -- flag ) Float equal |  |
| `F.` | ( a -- ) Print float |  |
| `FABS` | ( a -- \|a\| ) Float abs |  |
| `FNEGATE` | ( a -- -a ) Float negate |  |
| `F/` | ( a b -- a/b ) Float divide |  |
| `F*` | ( a b -- a*b ) Float multiply |  |
| `F-` | ( a b -- a-b ) Float subtract |  |
| `F+` | ( a b -- a+b ) Float add |  |

## `STRING`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `STRINT` | ( cstr -- n flag ) Alias for STR>NUM |  |
| `COMPARE` | ( s1 s2 -- n ) Alias for STRCMP |  |
| `S+` | ( dst src -- dst ) Alias for STRCAT |  |
| `S!` | ( dst src -- dst ) Alias for STRCPY |  |
| `STRREAL` | ( cstr -- r flag ) Parse float from string |  |
| `FSTRFORM` | ( r fmt dst -- dst ) Format float into dst |  |
| `STRFORM` | ( n fmt dst -- dst ) Format int into dst |  |
| `STRCHAR` | ( cstr ch -- ptr\|0 ) Find char in string |  |
| `SUBSTR` | ( src start len dst -- dst ) Extract substring |  |
| `STR>NUM` | ( cstr -- n flag ) Parse integer from string |  |
| `STRDUP` | ( cstr -- copy ) Duplicate string on heap |  |
| `STRFIND` | ( hay needle -- ptr\|0 ) Find substring |  |
| `STRCAT` | ( dst src -- dst ) Concatenate string |  |
| `STRCPY` | ( dst src -- dst ) Copy string |  |
| `STRCMP` | ( s1 s2 -- n ) Compare strings |  |
| `STRLEN` | ( cstr -- n ) String length |  |
| `S"` | ( "ccc<quote>" -- cstr ) Inline C string literal | IMM |

## `ARRAY`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `[]` | ( base idx -- addr ) Index into cell array |  |
| `CELLS` | ( n -- bytes ) Convert cell count to bytes |  |
| `CMOVE` | ( src dst n -- ) Copy n bytes |  |
| `FILL` | ( addr n byte -- ) Fill n bytes with byte |  |
| `RESIZE` | ( ptr bytes -- newptr ) Reallocate memory |  |
| `FREE` | ( ptr -- ) Free allocated memory |  |
| `ALLOC` | ( bytes -- ptr ) Allocate memory |  |

## `SYSTEM`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `WAITPID` | ( pid -- status ) Wait for child process and return exit code |  |
| `SPAWN-CMD` | ( cmd in out err -- pid\|-1 ) Run cmd with fds attached (-1 to inherit) |  |
| `FD-CLOSE` | ( fd -- ) Close raw file descriptor |  |
| `FD>FILE` | ( fd mode -- fp\|0 ) Wrap file descriptor as FILE* |  |
| `PIPE` | ( -- rfd wfd ) Create a POSIX pipe |  |
| `CLOCK` | ( -- ticks ) Processor time in clock ticks |  |
| `TIME` | ( -- sec ) Current Unix timestamp |  |
| `GETENV` | ( cstr -- val\|0 ) Get environment variable |  |
| `SYSTEM` | ( cstr -- rc ) Execute shell command |  |

## `DEBUG`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `MEMSTAT` | ( -- ) Print stack, return stack, and heap usage |  |
| `WORDSUNUSED` | ( -- ) List words that have not been executed |  |
| `WORDSUSED` | ( -- ) List words that have been executed |  |

## `BLOCK`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `BLK!` | ( val blk idx -- ) Bounds-checked cell store |  |
| `BLK@` | ( blk idx -- val ) Bounds-checked cell fetch |  |
| `BLK-COPY` | ( src-blk -- dst-blk ) Duplicate a heap block |  |
| `BLK-RESIZE` | ( blk bytes -- blk' ) Resize a heap block |  |
| `BLK-DATA` | ( blk -- addr ) Data pointer of heap block |  |
| `BLK-LEN` | ( blk -- bytes ) Byte length of heap block |  |
| `BLK-FREE` | ( blk -- ) Free a heap block |  |
| `BLK-NEW` | ( bytes -- blk ) Allocate a zeroed heap block |  |

## `THREADS`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `UNLOCK` | ( mtx -- ) Unlock mutex |  |
| `LOCK` | ( mtx -- ) Lock mutex |  |
| `MUTEX-FREE` | ( mtx -- ) Destroy and free a mutex |  |
| `MUTEX-NEW` | ( -- mtx ) Create a new mutex |  |
| `DETACH` | ( thr -- ) Detach thread |  |
| `JOIN` | ( thr -- res ) Wait for thread and return top of its stack |  |
| `SPAWN` | ( xt -- thr ) Dispatch word xt on a new thread |  |

## `ASYNC`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `AWAIT` | ( fut -- res ) Wait for future, return result, and free future |  |
| `POLL` | ( fut -- flag ) Non-blocking check if future is complete |  |
| `ASYNC` | ( xt -- fut ) Run word xt asynchronously, returning a future |  |

## `DECOMP`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `SEE` | ( "name" -- ) Decompile next word |  |
| `XT-SEE` | ( xt -- ) Decompile word by execution token |  |

## `TIMER`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `USLEEP` | ( us -- ) Sleep for us microseconds |  |
| `MS` | ( ms -- ) Sleep for ms milliseconds |  |
| `NOW-NS` | ( -- ns ) Monotonic clock in nanoseconds |  |

## `RAND`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `FRAND` | ( -- r ) Random float in [0.0, 1.0) |  |
| `RAND-RANGE` | ( lo hi -- n ) Random integer in [lo, hi) |  |
| `RAND` | ( -- n ) Random integer |  |
| `SRAND` | ( seed -- ) Seed PRNG |  |

## `REGEX`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `RE-FREE` | ( re -- ) Free compiled regex |  |
| `RE-MATCH` | ( str re -- flag ) Match string against compiled regex |  |
| `RE-COMP` | ( pattern -- re\|0 ) Compile POSIX extended regex |  |

## `NET`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `SOCK-RECV` | ( buf max fd -- n ) Receive bytes from socket |  |
| `SOCK-SEND` | ( buf len fd -- sent ) Send bytes on socket |  |
| `SOCK-ACCEPT` | ( fd -- client-fd\|-1 ) Accept incoming connection |  |
| `SOCK-LISTEN` | ( port fd -- rc ) Bind and listen on port |  |
| `SOCK-CONNECT` | ( ip port fd -- rc ) Connect TCP socket |  |
| `SOCK-CLOSE` | ( fd -- ) Close a socket |  |
| `SOCK-TCP` | ( -- fd\|-1 ) Create a TCP socket |  |

## `DL`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `CCALL2` | ( a b fn -- ret ) Call 2-arg C function returning cell |  |
| `CCALL1` | ( a fn -- ret ) Call 1-arg C function returning cell |  |
| `CCALL0` | ( fn -- ret ) Call 0-arg C function returning cell |  |
| `DLCLOSE` | ( handle -- rc ) Close shared library |  |
| `DLSYM` | ( handle name -- sym\|0 ) Look up symbol in shared library |  |
| `DLOPEN` | ( path -- handle\|0 ) Open shared library |  |

## `JSON`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `_SKIP-WS` | (no documentation) |  |
| `_STREQ-N` | (no documentation) |  |
| `_STRLEN` | (no documentation) |  |
| `_COPY-QSTR` | (no documentation) |  |
| `_COPY-BARE` | (no documentation) |  |
| `JSON-GET` | ( json key buf max -- flag ) Extract string/number value for key |  |

## `HTTP`

| Word | Stack Effect & Description | Flags |
| --- | --- | --- |
| `HTTP-POST` | ( host port path body buf max -- n ) HTTP/1.0 POST request |  |
| `HTTP-GET` | ( host port path buf max -- n ) HTTP/1.0 GET request |  |
