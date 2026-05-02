# Contributing

#### This document aims to describe how we should work together


## Naming conventions

### Code

Code is written in c17

**Constants** are written in _ALLCAPS_

**variables** are written in _camelCase_

**structures** are written in _camelCase_ and have to end with a \_struct. ex :  struct camelCase\_struct

**typedefs** are written in _PascalCase_

**functions** start with an f and are written in _camelCase_. ex : ffactorFruits(...)

**Enums** start with an E and are written in _camelCase_. ex : EdayName

### Commiting

All commits must be done in the unstable branch.

commits _must_ be short. They _should_ be docummented with the doxygen syntax with _at least_ a short explanation of the function, pre-conditions and post-conditions.
They _should_ have tests for big functions (very short functions don't necessarily need them).

However, the code **MUST** be compilable before commiting.

remember : **pull, modify, commit, push**
