# Design

The idea behind GXGetOpt is the following:

1. We start by considering `getopt_long` to be a **parser generator** rather than a parser. That is, only once you've defined a set of options do you have a parser for a particular grammar. This grammar is defined both by the general rules of `getopt_long` and the specific options you define.

2. Under this view, it can be said that there is a **set** of grammars which can be defined by a `getopt_long` parser. This set is infinite, but it is not unrestrained: it *is* possible to describe this set totally. Call this set $G$. For any grammar in $G$, there is a `getopt_long` parser which can parse it.

3. GXGetOpt is intended to be a parser generator for a **strict superset** of $G$ (call it $G'$): that is, a `getopt_long` parser is simply a special-case of a GXGetOpt parser, and any grammar in the set $G$ can also be parsed by a GXGetOpt parser. However, there are grammars which can be defined by a GXGetOpt parser which cannot be defined by a `getopt_long` parser.

Crucially, the set $G'$ is also totally describable, and the GXGetOpt parser generator is intended to be a complete parser generator for $G'$.

It is not the goal that GXGetOpt be itself a "superset" of `getopt_long`, but that the set of grammars which it parses should be a superset of the set of grammars which `getopt_long` parses. That is, the **programming interface** of GXGetOpt is not intended to be directly compatible with the programming interface of `getopt_long`. The *user-facing interface* is the grammar.

Likewise we do not consider the "behavior" of `getopt_long` to be important to replicate, insofar as that behavior is not *parsing* behavior. For example, how `getopt_long` responds to unrecognized options, or how it handles the end-of-options marker, is not considered to be part of the grammar which it parses, but a part of the set of semantic actions which it performs while parsing. These semantic actions are not part of the grammar, and are not necessarily replicated by GXGetOpt, although these behaviors can be implemented by an application which uses GXGetOpt if desired.

By default, GXGetOpt behaves very similarly to `getopt_long` with the `RETURN_IN_ORDER` flag enabled (although there is the slight difference that `getopt_long` simply "quits" when it reaches the end-of-options marker, while GXGetOpt continues to return non-option arguments until the end of the input is reached).

## $G$ and $G'$

### $G$: `getopt_long` grammars

The set $G$ (grammars parseable by `getopt_long`) can be described by the following EBNF grammar and accompanying set of constraints:

#### EBNF

The following EBNF defines the set of well-formed command lines. A string outside the language is rejected; how such an error is reported (sentinels, exceptions, error codes, etc) is a *semantic action*, not a part of the grammar.

```ebnf
command-line       = { argv-separator, pre-terminator-element },
                     [ argv-separator, terminator,
                       { argv-separator, post-operand } ] ;

pre-terminator-element
                   = short-option
                   | long-option
                   | pre-operand ;

short-option       = "-", short-cluster ;

short-cluster      = { short-noarg }, short-terminal ;

short-terminal     = short-noarg
                   | short-optarg, [ nonempty-attached-suffix ]
                   | short-reqarg, ( nonempty-attached-suffix
                                   | argv-separator, argv-token ) ;

long-option        = "--", long-noarg
                   | "--", long-optarg
                   | "--", long-optarg, "=", attached-value
                   | "--", long-reqarg, argv-separator, argv-token
                   | "--", long-reqarg, "=", attached-value ;

terminator         = "--" ;

nonempty-attached-suffix
                   = ? one or more remaining characters in current argv token ? ;

attached-value    = ? zero or more remaining characters in current argv token ? ;

argv-separator     = ? boundary between argv tokens ? ;
argv-token         = ? any complete argv token ? ;

pre-operand = "-"
            | ? complete argv token not beginning with "-" ? ;

post-operand = argv-token ;
```

#### Constraints

The classes `short-{no,opt,req}arg` and `long-{no,opt,req}arg` are *user-defined* (configurable), and constrained.

##### Shortopt constraints

1. No two shortopts may be identical. This restriction is cross-class: no `short-{no,opt,req}arg` can be identical to any other `short-{no,opt,req}arg`, regardless of whether they belong to the same class.
2. A shortopt may be any single printable, non-whitespace ASCII byte (decimal 33 to 126), **excluding** `-`, `:`, and `;`. Other integer values may be used as unique identifiers, which will not be parsed as short options (result in *long-only* options).

##### Longopt constraints

1. No two longopts may be identical. Again, this restriction is cross-class.
2. A longopt may be any sequence of bytes, *not* containing `=`.


In practice, `getopt_long` does not prevent you from defining two options with the same identifier (short or long). Instead, this constraint manifests as a parsing bug, in that only one of them will ever be selected.

There is a further implementation detail that all proper prefixes to registered longopts are automatically added to the longopt's class so long as they are unambiguous, and exact-matches win even if they are also prefixes of longer options. This behavior *is* replicated by GXGetOpt.

#### Notes

The particular configuration of `getopt_long` may alter certain aspects of its behavior, but these do not alter the fundamental *grammar* being parsed.

For example, `getopt_long` may be configured to permute arguments s.t. all non-option arguments are moved to the end (after the `--` terminator), or it may be configured to return all options in exactly the order they were received. It may also be configured to stop as soon as it hits any non-option argument, and then be told to start again after the application has processed it.

Another configuration could use the `W;` extension, which causes `getopt_long` to *reinterpret* arguments to a `-W` short-option as being themselves long-options.

In general, these "extra" configurations take the form of conceptual pre-processing, that is, *conceptually* they are altering the input before parsing it according to exactly the same grammar described above. The implementation may or may not in fact pre-process input, but it is *equivalent* to pre-processing and may be described in that way. Moreover: it's important that we *do* describe it in that way, or we wouldn't be able to have a single definitive EBNF description.

#### Summary

An option grammar belongs to the set $G$ if and only if it is defined by the above EBNF with an accompanying set of definitions for the `{short,long}-{no,opt,req}arg` classes that satisfy the above constraints.

### Generalizing $G$ to $G'$: GXGetOpt grammars

GXGetOpt is a complete parser generator for the set $G' \supsetneq G$. This is achieved by generalizing both the above EBNF and constraints.

#### EBNF

```ebnf
command-line       = { argv-separator, pre-terminator-element },
                     [ argv-separator, terminator,
                       { argv-separator, post-operand } ] ;

pre-terminator-element
                   = short-option
                   | long-option
                   | pre-operand ;

short-option       = short-prefix, short-cluster ;

short-cluster      = { short-noarg }, short-terminal ;

short-terminal     = short-noarg
                   | short-optarg, [ nonempty-attached-suffix ]
                   | short-reqarg, ( nonempty-attached-suffix
                                   | argv-separator, argv-token ) ;

long-option        = long-prefix, long-noarg
                   | long-prefix, long-optarg
                   | long-prefix, long-optarg, long-arg-separator, attached-value
                   | long-prefix, long-reqarg, argv-separator, argv-token
                   | long-prefix, long-reqarg, long-arg-separator, attached-value ;

terminator         = "--" ;

nonempty-attached-suffix
                   = ? one or more remaining characters in current argv token ? ;

attached-value    = ? zero or more remaining characters in current argv token ? ;

argv-separator     = ? boundary between argv tokens ? ;
argv-token         = ? any complete argv token ? ;

pre-operand = "-"
            | ? complete argv token not beginning with short-prefix or long-prefix ? ;

post-operand = argv-token ;
```

The EBNF for $G'$ is almost identical to that for $G$, except:

1. The hard-coded `"-"` and `"--"` option prefixes have been replaced with two more user-defined (constrained) classes: `short-prefix` and `long-prefix`.
2. The hard-coded `"="` separator (for providing attached arguments to long-options) has been replaced with another user-defined (constrained) class: `long-arg-separator`

The default configuration for GXGetOpt has `short-prefix = "-"`, `long-prefix = "--"`, and `long-arg-separator = "="`, which expands to an EBNF identical to that for the set $G$.

#### Constraints

The classes `{short,long}-prefix`, `{short,long}-{no,opt,req}arg`, and `long-arg-separator` are *user-defined* (configurable), and constrained.

##### Prefix constraints

1. There may be at most 2 short-prefixes and 2 long-prefixes
2. No two prefixes may be identical. This is a cross-class constraint.
3. A prefix is any sequence of bytes.

GXGetOpt can also be configured to add a second set of prefixes (one extra short-prefix and one extra long-prefix) called "negated prefixes." Negations are disabled by default, and if enabled, the defaults are `short-prefix = "-" | "+"` and `long-prefix = "--" | "++"`, where `+` and `++` are the negated forms of the short and long prefixes, respectively.

Negation is a *semantic* property, not a *syntactic* one. Whether an option is parsed as "negated" is determined by *which* prefix matched, not as a separate grammatical production.

##### Shortopt constraints

1. No two shortopts may be identical. This restriction is cross-class: no `short-{no,opt,req}arg` can be identical to any other `short-{no,opt,req}arg`, regardless of whether they belong to the same class.
2. A shortopt may be any single printable, non-whitespace ASCII byte (decimal 33 to 126). Other integer values may be used as unique identifiers, which will not be parsed as short options (result in *long-only* options).

Unlike `getopt_long`, the values `-`, `:` and `;` *are* permitted, so long as they do not create grammatical ambiguities. GXGetOpt detects and rejects grammatical ambiguities at compile-time.

If a shortopt named `-` is defined, the end-of-options terminator `--` takes precedence in parsing.

##### Longopt constraints

1. No two longopts may be identical. Again, this restriction is cross-class.
2. A longopt may be any sequence of bytes, *not* containing the defined `long-arg-separator` character (default `"="`).

In the case of GXGetOpt, identical identifiers (either short or long) are rejected at compile-time.

##### Longopt argument separator constraints

The longopt argument separator may be any single, printable, non-whitespace ASCII character. The default value is `=`.

This separator is used to attach arguments directly to long options, e.g. `--long-opt=value` instead of `--long-opt value`.

Long-option names *may not* contain the defined separator character.

##### Constraint against grammatical ambiguity

GXGetOpt prohibits configurations which create grammatical ambiguity. If an input string may be parsed in two different ways, the grammar will be rejected at compile-time.

One example of this is `short prefix + short option cluster` looking identical to `long prefix [ + long option]`. Suppose a short-option prefix is `ab` and a long-option prefix is `abc`: this configuration is only valid so long as no short option `c` is defined, in which event the input string `abc` would have two parses (`ab` [short prefix] + `c` [short option], and `abc` [long prefix] + [empty long option string]).

GXGetOpt is able to verify non-ambiguity at compile-time through simple prefix-relation checks. The time complexity of this check is $O(\text{max prefix length} \times \log_2(\text{number of long-options}))$. This is effectively constant for realistic configurations, and extremely fast even for deliberately adversarial configurations.

#### Summary

An option grammar belongs to the set $G'$ if and only if it is defined by the above EBNF with an accompanying set of definitions for the `{short,long}-{no,opt,req}arg` classes, the `{short,long}-prefix` classes, and the `long-arg-separator` character that satisfy the above constraints. All grammars that belong to $G$ also belong to $G'$.

An interesting and useful fact is that *both* conventional Unix-style option parsing *and* conventional DOS-style option parsing are simply different special cases of GXGetOpt, and covered by the set $G'$.

The conventional `getopt_long` class of grammars $G$ (the *nix style) is simply the special case that GXGetOpt is configured as:

1. `short-prefix = "-"`
2. `long-prefix = "--"`
3. `long-arg-separator = "="`
4. Negations disabled

This configuration is also the *default* configuration in GXGetOpt.

A DOS-style CLI option parser is just another special case of GXGetOpt configuration (although, there is no canonical/definitive convention analogous to `getopt_long`):

1. All options configured long-only, even if single characters (this prevents option clustering, which is not conventional in DOS)
2. `long-prefix = "/"`
3. `long-arg-separator = ":"`
4. Negations disabled, **or** negated long-prefix set to `"/-"` (negated options were/are rare in DOS, but generally used this form when present)
