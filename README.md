# Playing with Generators

This is just to exercise mgclex (https://github.com/maxgoren/mgclex) and mgcpgen (https://github.com/maxgoren/mgcpgen)
it is a grammar for a simple javascript-like language 

To re-generate lexer & parser:
```
    mgclex alglike.mlex inclue/lexer_matrix.hpp
    mgcpgen alglike.mgrm include/hellapint.hpp
```

to play with language/interpreter
```
    g++ alglike.cpp -o alglike
    ./alglike
```
