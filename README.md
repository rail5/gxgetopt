# GXGetOpt

**G**eneralized e**X**tended getopt

See the Design section for an explanation of what is meant by "generalized."

## What is it?

GXGetOpt is a C++23, header-only, cross-platform, compile-time-configured command-line option parser.

The default configuration parses like `getopt_long` (the test suite covers `getopt_long` parity).

GXGetOpt can also be configured to use custom option prefixes (other than `-` and `--`), and a second *negated* set of prefixes (e.g., `+`, or `no-`) which are also configurable. Parser configuration is validated at compile-time.

GXGetOpt also automatically generates a pre-formatted "help string" at compile-time, based on the provided option definitions and prefixes, detailing the available options and how to use them.

## Status

The implementation is complete but the API is still subject to change before a v1.0.0 release.

## Usage

More complete API documentation is TBD.

### Case 1: Basic (`getopt_long`-like) usage

```cpp
#include "gxgetopt.h"
#include <iostream>
#include <filesystem>

int main(int argc, char* argv[]) {
	GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG{},
		GXGetOpt::Option<'h', "help", "Display this help message">{},
		GXGetOpt::Option<'x', "set-x", "Set the value of x", "arg", GXGetOpt::ArgumentRequirement::OptionalArgument>{},
		GXGetOpt::Option<'o', "output", "Output file", "file", GXGetOpt::ArgumentRequirement::RequiredArgument>{}
	> parser;

	parser.setInputSource(argc, argv);
	std::string x = "default value";
	std::filesystem::path outputFile;

	while (auto opt = parser.next()) {
		switch (opt.getShortOption()) {
			case 'h':
				std::cout << "Options:\n";
				std::cout << parser.getHelpString();
				break;
			case 'x':
				x = opt.getArgument().value_or("default value");
				break;
			case 'o':
				outputFile = opt.getArgument().value();
				break;
			case GXGetOpt::Sentinel::UnrecognizedOption:
				std::cout << "Unrecognized option: " << opt.getParsedOptionString() << '\n';
				break;
			case GXGetOpt::Sentinel::MissingRequiredArgument:
				std::cout << "Missing required argument for option: " << opt.getParsedOptionString() << '\n';
				break;
			case GXGetOpt::Sentinel::NonOptionArgument:
				std::cout << "Received non-option argument: " << opt.getArgument().value() << '\n';
				break;
		}
	}
```

### Case 2: Custom prefixes

```cpp
// ...
GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"/", "//">{},
	GXGetOpt::Option<'h', "help", "Display this help message">{},
	GXGetOpt::Option<'x', "set-x", "Set the value of x", "arg", GXGetOpt::ArgumentRequirement::OptionalArgument>{}
> parser;
```

Under this configuration, the parser will recognize `/h` and `//help` as the help option, and `/x` and `//set-x` as the set-x option.

### Case 3: Negated prefixes

```cpp
// ...
GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"-", "--", true, "+", "++">{},
	GXGetOpt::Option<'h', "help", "Display this help message">{},
	GXGetOpt::Option<'x', "set-x", "Set the value of x", "arg", GXGetOpt::ArgumentRequirement::OptionalArgument>{}
> parser;
```

Under this configuration, the parser will recognize `-h`, `--help`, `+h`, and `++help` as the help option. If the prefix is either `+` or `++`, the option is considered negated, and this can be checked with `opt.isNegated()`.

This may be useful, e.g., for flag-based options where the user can explicitly enable or disable a feature, as in Bash's `set -o` and `set +o` commands.

### Case 4: GCC-style nested option parsers

```cpp
// Outer parser: recognizes -W...
GXGetOpt::OptionParser<
    GXGetOpt::ParserCFG{},
    GXGetOpt::Option<'W', "warning", "Set a warning option", "warning_option", GXGetOpt::ArgumentRequirement::RequiredArgument>{},
    GXGetOpt::Option<'h', "help", "Display this help message">{}
> main_parser;

// Inner parser: recognizes argument to -W
// e.g., -Wunused-variable, -Wno-unused-variable, -Werror=unused-variable
GXGetOpt::OptionParser<
    GXGetOpt::ParserCFG<"-", "", true, "+", "no-">{},
    GXGetOpt::Option<1001, "unused-variable", "Enable/disable unused variable warnings">{},
    GXGetOpt::Option<1002, "error", "Enable/disable treating warnings as errors", "warning_option", GXGetOpt::ArgumentRequirement::OptionalArgument>{},
    GXGetOpt::Option<1003, "help", "Display this help message">{}
> warning_parser;

auto handle_warning_option = [&warning_parser](std::string_view arg) {
    warning_parser.setInputSource({&arg, 1});
    auto opt = warning_parser.next();
    switch (opt.getShortOption()) {
        case 1001:
            std::cout << (opt.isNegated() ? "Disabling" : "Enabling") << " unused variable warnings\n";
            break;
        case 1002: {
            std::string_view warning_option = opt.getArgument().value_or("all");
            std::cout << (opt.isNegated() ? "Disabling" : "Enabling") << " warnings as errors for: " << warning_option << '\n';
            break;
        }
        case 1003:
            std::cout << "Each option can be prefixed with 'no-' to disable it.\n"
              << "Warning options:\n"
              << warning_parser.getHelpString();
            break;
        default:
        case GXGetOpt::Sentinel::UnrecognizedOption:
            std::cout << "Unknown warning option: " << opt.getParsedOptionString() << '\n';
            break;
    }
};

main_parser.setInputSource(argc, argv);

while (auto opt = main_parser.next()) {
    switch (opt.getShortOption()) {
        case 'W':
            handle_warning_option(opt.getArgument().value());
            break;
        case 'h':
            std::cout << "Options:\n"
              << main_parser.getHelpString();
            break;
    }
}
```

The above configures 2 parsers. The main parser recognizes `-W`, and dispatches its *argument* to the secondary parser.

Under this configuration, the program will recognize `-Wunused-variable` and `-Wno-unused-variable` (to enable or disable, respectively). The program will also recognize `-Werror`, `-Werror=unused-variable`, `-Wno-error=unused-variable`, etc.

Each parser in the above example also automatically generates its own help string at compile-time. The outer parser's help string will be printed on `-h`, and the inner parser's help string will be printed on `-Whelp`.

```
$ program -h
Options:
  -W, --warning <warning_option> Set a warning option
  -h, --help                     Display this help message

$ program -Whelp
Each option can be prefixed with 'no-' to disable it.
Warning options:
  unused-variable        Enable/disable unused variable warnings
  error[=warning_option] Enable/disable treating warnings as errors
  help                   Display this help message
```

## Design

The idea behind GXGetOpt is the following:

1. We start by considering `getopt_long` to be a **parser generator** rather than a parser. That is, only once you've defined a set of options do you have a parser for a particular grammar. This grammar is defined both by the general rules of `getopt_long` and the specific options you define.

2. Under this view, it can be said that there is a **set** of grammars which can be defined by a `getopt_long` parser. This set is infinite, but it is not unrestrained: it *is* possible to describe this set totally. Call this set $G$. For any grammar in $G$, there is a `getopt_long` parser which can parse it.

3. GXGetOpt is intended to be a parser generator for a **strict superset** of $G$ (call it $G'$): that is, a `getopt_long` parser is simply a special-case of a GXGetOpt parser, and any grammar in the set $G$ can also be parsed by a GXGetOpt parser. However, there are grammars which can be defined by a GXGetOpt parser which cannot be defined by a `getopt_long` parser.

Crucially, the set $G'$ is also totally describable, and the GXGetOpt parser generator is intended to be a complete parser generator for $G'$.

It is not the goal that GXGetOpt be itself a "superset" of `getopt_long`, but that the set of grammars which it parses should be a superset of the set of grammars which `getopt_long` parses. That is, the **programming interface** of GXGetOpt is not intended to be directly compatible with the programming interface of `getopt_long`. The *user-facing interface* is the grammar.

Likewise we do not consider the "behavior" of `getopt_long` to be important to replicate, insofar as that behavior is not *parsing* behavior. For example, how `getopt_long` responds to unrecognized options, or how it handles the end-of-options marker, is not considered to be part of the grammar which it parses, but a part of the set of semantic actions which it performs while parsing. These semantic actions are not part of the grammar, and are not necessarily replicated by GXGetOpt, although these behaviors can be implemented by an application which uses GXGetOpt if desired.

By default, GXGetOpt behaves very similarly to `getopt_long` with the `RETURN_IN_ORDER` flag enabled (although there is the slight difference that `getopt_long` simply "quits" when it reaches the end-of-options marker, while GXGetOpt continues to return non-option arguments until the end of the input is reached).

### Ambiguity prevention

It is important that GXGetOpt should prevent grammatical ambiguity at compile-time.

An example of one such ambiguity: Short options are prefixed by `ab`, long options are prefixed by `abc`. Negations are disabled. One short option `c` is defined which takes an argument. One long option `d` is defined. In this case, the string `abcd` has two valid parses: short-option `c` with argument `d`, and long-option `d` with no argument.

This ambiguity is detected at compile-time and results in a compiler error. We detect ambiguities by building state machines for each option type and checking for intersections between them: for each pair of state machines, if there exists an identical set of state transitions which results in an `accept` state in both machines, then the grammars are ambiguous, and the program will not compile.

## License

GXGetOpt is free software licensed under the [GPL-2.0-or-later](https://spdx.org/licenses/GPL-2.0-or-later.html) license.
