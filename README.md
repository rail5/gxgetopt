# GXGetOpt

Generalized XGetOpt: a "generalized" form of [XGetOpt](https://github.com/rail5/xgetopt).

Documentation and full implementation still TBD.

## What is it?

XGetOpt (not this one, the other one) is a C++20 "constexpr-first" wrapper around POSIX `getopt_long`. By "constexpr-first," we mean that it does as much as possible at compile-time (e.g., option definitions and validation) and runtime work is restricted to the actual parsing.

The idea behind GXGetOpt is the following:

1. We start by considering `getopt_long` to be a **parser generator** rather than a parser. That is, only once you've defined a set of options do you have a parser for a particular grammar, and that grammar is defined by a combination of *a)* the universal rules imposed by `getopt_long` and *b)* the user-provided option definitions. The universal rules are things like: short-options may be clustered, long-options are prefixed with `--`, and so on.

2. Under this view, it can be said that there is a **set** of grammars which can be defined by a `getopt_long` parser. This set is infinite, but it is not unrestrained: it *is* possible to describe this set totally. Call this set $G$. For any grammar in $G$, there is a `getopt_long` parser which can parse it.

3. GXGetOpt is intended to be a parser generator for a **strict superset** of $G$: that is, a `getopt_long` parser is simply a special-case of a GXGetOpt parser, and any grammar in the set $G$ can also be parsed by a GXGetOpt parser. However, there are grammars which can be defined by a GXGetOpt parser which cannot be defined by a `getopt_long` parser.

### Why superset?

Here are 3 *very common* cases of command-line option grammars:

Grammar 1. The ordinary `getopt_long` grammar. Short options are each specified as `-a`, `-b`, etc., and can be clustered as `-ab`. Long options are specified as `--foo`, `--bar`, etc. This is the majority of CLI option grammars out there.

Grammar 2. The enable/disable flag grammar. This grammar does not belong to the set $G$. Short options are prefixed by *either* `-` or `+`: if prefixed by `+`, they are *negated*. Bash's `set` command is an example of this in practice: `set -o noclobber` enables the `noclobber` option, while `set +o noclobber` disables it.

Grammar 3. Consider the grammar describing GCC's warning flags. Each warning flag is given as an argument to `-W`: `-W` itself is an option belonging to an ordinary grammar in set $G$. The argument to `-W`, however, is parsed according to a different grammar: long-options only (e.g., `unused-variable` in `-Wunused-variable`), long-options have a null (epsilon) prefix, and negation is possible with a prefix of `no-`, as in `no-unused-variable` in `-Wno-unused-variable`. Some of these options take arguments, specified in the usual `getopt_long` way, as in `-Werror=unused-variable`.

Of the above, only grammar 1 can actually be parsed by a `getopt_long` parser, because only grammar 1 belongs to the set $G$. GXGetOpt intends to superset $G$ to $G'$, where $G'$ includes grammars 2 and 3, as well as many others.

### How superset?

1. Allow user-configurable prefixes for each option type. `-` and `--` are the standard (default) prefixes for short and long options, respectively, but the user can specify any prefix they want. At most *one* option type may have a null prefix. Each option type must have a unique prefix.

2. Offer a `enable_negation` flag, which is disabled by default (s.t. the default case of GXGetOpt produces a parser which is equivalent equivalent to a `getopt_long` parser). If negation is enabled, two more option types are added (with two more corresponding prefixes): negated short options and negated long options. The prefixes for these two types are also user-configurable, but they must be distinct from the prefixes of the other option types. The default prefixes for negated short and long options are `+` and `++`, respectively.

3. Prevent grammatical ambiguity at compile-time. An example of one such ambiguity: Short options are prefixed by `ab`, long options are prefixed by `abc`. Negations are disabled. One short option `c` is defined which takes an argument. One long option `d` is defined. In this case, the string `abcd` has two valid parses: short-option `c` with argument `d`, and long-option `d` with no argument. This ambiguity is detected at compile-time and results in a compiler error. We detect ambiguities by building state machines for each option type and checking for intersections between them: for each pair of state machines, if there exists an identical set of state transitions which results in an `accept` state in both machines, then the grammars are ambiguous.

Hopefully as this develops I'll also figure out a simpler way to explain what it is and what it does.
