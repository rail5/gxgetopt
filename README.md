# GXGetOpt

GXGetOpt is a C++20, header-only, platform-agnostic, zero-allocation, compile-time-configured command-line option parser.

GXGetOpt (**G**eneralized, e**X**tended getopt) is properly viewed as a *parser generator* for a strict superset of grammars parseable by `getopt_long`. See [Design](docs/Design.md) for an explanation of this.

## Highlights

 - Header-only, no external dependencies
 - Compile-time configuration of option grammar and parser behavior
 - Default option grammar equivalent to `getopt_long` -- a familiar CLI syntax for users
 - Automatic generation of a pre-formatted help string at compile-time, based on the provided option definitions and prefixes
 - Configurable option prefixes (short and long)
 - Negated option prefixes (e.g., `+` or `no-`) as configurable optional extensions to the grammar
 - Support for optional and required arguments
 - Support for short options, long options, short option clustering, and long option abbreviations
 - Support for various input sources (`argc`/`argv`, `std::span<std::string_view>`, etc)
 - Compile-time validation of parser configuration, including grammar ambiguity detection

## One-minute example

```cpp
#include "gxgetopt.h"
#include <iostream>
int main(int argc, char* argv[]) {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'h', "help", "Display this help message">,
		GXGetOpt::Option<'o', "output", "Output file", GXGetOpt::RequiredArgument, "file">
	>;
	Parser parser;
	parser.setInputSource(argc, argv);
	while (auto opt = parser.next()) {
		switch (opt.getShortOption()) {
			case 'h':
				std::cout << "Options:\n" << parser.getHelpString();
				break;
			case 'o':
				std::cout << "Output file: " << opt.getArgument().value() << '\n';
				break;
			case GXGetOpt::Sentinel::UnrecognizedOption:
			default:
				std::cout << "Unrecognized option: " << opt.getParsedOptionString() << '\n';
				break;
			case GXGetOpt::Sentinel::MissingRequiredArgument:
				std::cout << "Missing required argument for option: " << opt.getParsedOptionString() << '\n';
				break;
			case GXGetOpt::Sentinel::NonOptionArgument:
				std::cout << "Non-option argument: " << opt.getArgument().value() << '\n';
				break;
		}
	}
}
```

## Usage

### Case 1: Basic (`getopt_long`-like) usage

```cpp
#include "gxgetopt.h"
#include <iostream>
#include <filesystem>

int main(int argc, char* argv[]) {
	GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'h', "help", "Display this help message">,
		GXGetOpt::Option<'x', "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">,
		GXGetOpt::Option<'o', "output", "Output file", GXGetOpt::RequiredArgument, "file">
	> parser;

	parser.setInputSource(argc, argv);
	std::string_view x = "default value";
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
	GXGetOpt::ParserCFG<"/", "//">,
	GXGetOpt::Option<'h', "help", "Display this help message">,
	GXGetOpt::Option<'x', "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">
> parser;
```

Under this configuration, the parser will recognize `/h` and `//help` as the help option, and `/x` and `//set-x` as the set-x option.

### Case 3: Negated prefixes

```cpp
// ...
GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"-", "--", true, "+", "++">,
	GXGetOpt::Option<'h', "help", "Display this help message">,
	GXGetOpt::Option<'x', "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">
> parser;
```

Under this configuration, the parser will recognize `-h`, `--help`, `+h`, and `++help` as the help option. If the prefix is either `+` or `++`, the option is considered negated, and this can be checked with `opt.isNegated()`.

This may be useful, e.g., for flag-based options where the user can explicitly enable or disable a feature, as in Bash's `set -o` and `set +o` commands.

### Case 4: GCC-style nested option parsers

```cpp
// Outer parser: recognizes -W...
GXGetOpt::OptionParser<
    GXGetOpt::ParserCFG<>,
    GXGetOpt::Option<'W', "warning", "Set a warning option", GXGetOpt::RequiredArgument, "warning_option">,
    GXGetOpt::Option<'h', "help", "Display this help message">
> main_parser;

// Inner parser: recognizes argument to -W
// e.g., -Wunused-variable, -Wno-unused-variable, -Werror=unused-variable
GXGetOpt::OptionParser<
    GXGetOpt::ParserCFG<"-", "", true, "+", "no-">,
    GXGetOpt::Option<1001, "unused-variable", "Enable/disable unused variable warnings">,
    GXGetOpt::Option<1002, "error", "Enable/disable treating warnings as errors", GXGetOpt::OptionalArgument, "warning_option">,
    GXGetOpt::Option<1003, "help", "Display this help message">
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

### Case 5: DOS-style option parser

```cpp
using OptionParser = GXGetOpt::OptionParser<
    GXGetOpt::ParserCFG<"-", "/", false, "+", "++", ':'>,
	GXGetOpt::Option<1000, "h", "Display this help message">,
	GXGetOpt::Option<1001, "x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">
>;

OptionParser parser;

parser.setInputSource(argc, argv);

std::string_view x = "default";

while (auto opt = parser.next()) {
    switch (opt.getShortOption()) {
        case 1001:
            x = opt.getArgument().value_or("default value");
            break;
        case 1000:
            std::cout << "Options:\n"
              << parser.getHelpString();
            break;
    }
}
```

The above configuration will recognize `/h`, `/x`, and `/x:argument`. Since options are long-only, they cannot be clustered. The short-prefix and the two negated prefixes are ignored, since all options are long-only and negations are disabled. The long-option-argument-separator character is configued to `:` instead of `=`, matching DOS conventions.

The generated help menu (printed from `/h`) also prints the configured syntax:

```
$ program /h
Options:
  /h       Display this help message
  /x[:arg] Set the value of x
```


## License

GXGetOpt is free software licensed under the [GPL-2.0-or-later](https://spdx.org/licenses/GPL-2.0-or-later.html) license.
