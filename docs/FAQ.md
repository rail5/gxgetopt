# FAQ

## Project fundamentals

### Is GXGetOpt portable?

Yes, fully. GXGetOpt is a header-only library, and it has no dependencies on any platform-specific libraries or APIs. It is written in standard C++20, and it should compile and run on any platform with a conforming C++20 compiler.

### Does it allocate?

No, GXGetOpt **never** performs any runtime dynamic memory allocation.

At **compile-time**, `std::string` and `std::vector` are used to create and validate the parser configuration and help string. These are compile-time constructs; the results of these computations are stored in `constexpr` variables which are read-only at runtime, and do not require any dynamic memory allocation.

### What is the relationship between GXGetOpt and `getopt_long`?

GXGetOpt is a parser generator for a strict superset of grammars parseable by `getopt_long`. The default configuration of GXGetOpt parses like `getopt_long`, and the test suite covers `getopt_long` parity. See [Design](Design.md) for more details.

The default configuration of GXGetOpt produces a parser which parses a grammar exactly equivalent to `getopt_long` (i.e., completely familiar to end-users). However, the library is designed to be generalized and extended, so it can also be configured to parse grammars which are not parseable by `getopt_long`.

### What are the expectations for stability and versioning?

GXGetOpt follows [Semantic Versioning](https://semver.org/).

Backward compatibility is guaranteed for all minor and patch releases,. Major releases (that is, breaking changes) are expected to be extremely rare, and will be accompanied by a migration guide.

The versions supported will always be the latest major version *and* the previous major version. For example, if the current release is 2.x.y, then *both* major version 2 and major version 1 will be supported. When version 3 is released, then version 1 will be dropped from support, and only 2 and 3 will be supported.

## Configuration and grammar

### How do negated prefixes work?

Negated prefixes are an optional extension, disabled by default. When enabled, they allow a second set of prefixes to be used to indicate negated options. For example, if the negated short option prefix is `+`, then `+h` would be a negated version of the short option `-h`. Similarly, if the negated long option prefix is `no-`, then `no-help` would be a negated version of the long option `--help`.

The parser will report negated options in the same way as positive options, but the application logic can check whether an option was negated by calling `isNegated()` on the `ParsedOption` object.

### What if I want some options to be negatable and some not?

You can enable negated prefixes in the parser configuration, and then set `GXGetOpt::NotNegatable` for any options which should not be negatable. For example:

```cpp
GXGetOpt::Option<'h', "help", "Display this help message",
        GXGetOpt::NoArgument, "", GXGetOpt::NotNegatable>
```

If a negated prefix is received for an option which is not negatable, then the parser will return a `ParsedOption` object with the short option set to `Sentinel::DisallowedNegation`, and the application can handle this as desired.

### What if I want to allow negated prefixes at one time, but disallow them at another time?

Each call to `next()` takes a template parameter `parseNegations`, which defaults to `true`. By calling `next<false>()`, you can temporarily disable parsing of negated prefixes, even if they are enabled in the parser configuration.

Under this configuration, the single parse will occur *as if* negations had been disabled in the parser configuration. This means that, depending on your parser configuration, they will either be treated as unrecognized options or as non-option arguments.

### How does the "long-option argument separator" work?

The long-option argument separator is a single character which is used to attach arguments to long-options directly, instead of giving arguments as separate tokens.

For example, if the long-option `--long-opt` requires an argument, and the long-option argument separator is `=`, then the following are equivalent:

```
--long-opt=arg
--long-opt arg
```

If a long-option takes an *optional* argument, then this same-token attachment is *required* to provide the argument. This is consistent with the behavior of `getopt_long`.

The separator can be configured to be any printable, non-whitespace ASCII character. The default is `=`.

For example, if the long-option argument separator is configured to be `:`, then the following are equivalent to the above:

```
--long-opt:arg
--long-opt arg
```

### Can unusual shortopt characters be used?

Yes. `getopt_long` restricts the special characters `-`, `:` and `;` from being used as short options. GXGetOpt does not have this restriction, and will allow any printable, non-whitespace ASCII character to be used as a short option, so long as it does not create ambiguity in the grammar.

Ambiguity checks happen at compile-time, so if a short option is used which creates ambiguity, the parser definition will fail to compile, rather than producing confusing runtime behavior. If you compile with C++26 or later, the compiler will provide a more detailed error message indicating a specific counter-example: a possible input string which could be parsed in multiple ways. For C++23 and earlier, the error message unfortunately can only state that an ambiguity exists, without providing a counter-example.

## Parsing behavior

### How are unknown options reported?

Unrecognized options are reported by returning a `ParsedOption` object with the short option set to `GXGetOpt::Sentinel::UnrecognizedOption`. The application can then check for this sentinel value and handle the unrecognized option as desired.

### How are missing required arguments reported?

Just as with unrecognized options, missing required arguments are reported by returning a `ParsedOption` object with the short option set to `GXGetOpt::Sentinel::MissingRequiredArgument`. The application can then check for this sentinel value and handle the missing argument as desired. The `ParsedOption` object will also contain the option string which was missing its required argument, so the application can report this to the user.

### What happens after `--`?

As is standard with `getopt_long` and conventional in Unix, all tokens after `--` are treated as non-option arguments, even if they look like options. The parser will return these tokens as `ParsedOption` objects with the short option set to `GXGetOpt::Sentinel::NonOptionArgument`. The application can then handle these non-option arguments as desired.

### How does the parser handle `-` as a single token?

POSIX requires that we treat the single token `-` as a non-option argument, and that's exactly what we do. The parser will return a `ParsedOption` object with the short option set to `GXGetOpt::Sentinel::NonOptionArgument`, and the argument will be `-`.

These two special cases (`--` and `-`) take parsing precedence in the event that they conflict with a defined option. For example, if the short option `-` is defined (such that it would be written as `--`), then the input token `--` will still be treated as the end-of-options terminator, and the input token `-` will still be treated as a non-option argument.

### How does the parser handle short-option clustering?

In exactly the same way as `getopt_long`. For example, if the short options `-a`, `-b`, and `-c` are defined, then the input string `-abc` is equivalent to `-a -b -c`. If any of the clustered short options accepts an argument, then the rest of the cluster is treated as the argument for that option. For example, if `-b` takes a required argument, then `-abc` is equivalent to `-a -b c`.

### How does the parser handle long-option abbreviations?

In exactly the same way as `getopt_long`. If a long option is defined, then any unambiguous prefix of that long option is accepted as an abbreviation. For example, if the long options `--verbose`, `--verbatim`, and `--ver` are defined, then:

1. The input string `--ver` is **NOT** ambiguous: it matches `--ver` exactly.
2. The input string `--verb` is ambiguous: it could match either `--verbose` or `--verbatim`. In this case, the parser will return a `ParsedOption` object with the short option set to `GXGetOpt::Sentinel::UnrecognizedOption`, and the application can handle this ambiguity as desired.
3. The input strings `--verbo` and `--verba` are **NOT** ambiguous: they match `--verbose` and `--verbatim`, respectively. So do all further continuations of those strings which continue to form prefixes of those long options.

## API usage

### Which `setInputSource()` overload should I use?

Probably the one which takes `argc` and `argv`.

There are 3 overloads of `setInputSource()`:

```cpp
void setInputSource(int argc, const char* const* argv, bool skip_argv0 = true);
void setInputSource(std::span<const char* const> args);
void setInputSource(std::span<const std::string_view> args);
```

Make sure that the lifetime of the input source is at least as long as the lifetime of the parser, since the parser works on non-owning *views* of the input strings, and does not make copies of them.

Regarding the first overload, the `skip_argv0` parameter is provided for convenience. If `true`, then the parser will skip the first token in the input source (which is conventionally the program name). If `false`, then the parser will treat the first token as a normal argument. If you're not sure, leave the default value of `true`, which is the same behavior as `getopt_long`.

### How do I get the remaining arguments after parsing?

After parsing, you can access the remaining arguments using the `getRemainingArgs()` method. This method is templated on constrained type `T`, which must be one of:

 - `std::pair<int, const char* const*>` (argc/argv pair)
 - `std::span<const char* const>` (span of C-style strings)
 - `std::span<const std::string_view>` (span of string views)

**CRUCIALLY**: The requested type **MUST** match the actual type of the input source which was set using `setInputSource()`. If the types do not match (or if no input source was set), then `getRemainingArgs<T>()` throws a `std::logic_error` exception.

The return type of `getRemainingArgs<T>()` is the type specified by `T`, and it contains all remaining arguments which have not yet been parsed. If all arguments have been parsed, then the returned container will be empty.

### Can I reuse one parser instance?

Yes, absolutely. You need to call `setInputSource()` again to set a new input source and clear the parser state. After that, you can call `next()` again to parse the new input source.

### Is `next()` thread-safe?

That depends on whether the parser's input source is thread-safe, and whether the *same parser instance* is used from multiple threads.

If the input source might be *modified* by another thread while parsing, then no. Concurrent *reads* are safe, but not concurrent writes.

The same parser instance should not be used from multiple threads concurrently. A parser's state variables are not atomic or protected by mutexes, so concurrent calls to `next()` on the *same parser instance* from multiple threads will result in undefined behavior.

However, multiple parser instances *can* be used concurrently from multiple threads, even with the same input source.

### How do I get the help string?

The help string is generated at *compile-time*, and can be retrieved by calling the static method `getHelpString()` on the parser type. For example:

```cpp
std::cout << "Options:\n" << Parser::getHelpString();
```

The help string is returned as a `std::string_view`. Each emitted line ends with a newline character; if the parser generates no help output, the view is empty.

To add section headings, usage notes, or examples, include `GXGetOpt::HelpText<"...">` entries among the parser's option definitions. They appear in declaration order and do not affect which options the parser recognizes. See the [API reference](API.md#helptext) for syntax and formatting details.

## Compile-time failures

### Why did my parser definition fail to compile?

GXGetOpt performs (*very fast*) compile-time validation of the parser configuration to guarantee that the grammar is **unambiguous** and *can* be parsed.

If your parser definition failed to compile, it's either because

- The parser configuration is invalid (e.g., duplicate option identifiers, duplicate prefixes, etc.), or
- The parser configuration is valid, but the grammar is ambiguous

And the error message will say which one.

If the grammar is ambiguous, this means that there exists at least one input string which could be parsed in multiple ways -- the parser has no way of knowing which way to parse it, and so the grammar is invalid.

Here's an example of ambiguity:

```cpp
using AmbiguousParser = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"-", "">,
	GXGetOpt::Option<'b', "", "Option b">,
	GXGetOpt::Option<'c', "", "Option c">,
	GXGetOpt::Option<1000, "-bc", "Option -bc">
>;
```

In the above: the short-option prefix is `-`, and long-options are specified without a prefix. The long option `-bc` is defined. The input string `-bc` could be parsed as either:

1. The long option `-bc`, or
2. The short option `-b` clustered together with the short option `-c`

In this case, the parser definition will fail to compile, and the compiler will report that the grammar is ambiguous.

### How do I diagnose ambiguity errors?

If you have a C++26 compiler available, then the compiler will provide a specific counter-example. In the case of the above example, the compiler will report that the input string `-bc` can be parsed in multiple ways. This should give substantial insight into the problem.

Unfortunately, C++ standards earlier than C++26 do not support these kinds of "dynamic" compile-time error messages, so the compiler will only report that there is *some input string* which can be parsed in multiple ways, without providing a specific counter-example. In this case, you will need to examine your parser configuration and look for any input strings which could be parsed in multiple ways.

Fortunately, these kinds of ambiguities are *extremely* rare in real-world parser configurations, and GXGetOpt's checks for them are *extremely* fast.

## Performance

### Is it fast?

Yes. It is expected to be marginally faster than `getopt_long`.

However: when was the last time that you felt like CLI option parsing was the bottleneck for your application?

Probably the speed-up will not be noticeable.

### What about compilation speed? Surely these compile-time checks must be expensive.

The time complexity of the compile-time ambiguity check is $O(P \times \log_2(N))$, where $P$ is the longest configured *prefix* length, and $N$ is the number of configured *long options*. In practice, this is effectively constant, with prefixes of only a few characters and a few dozen long options. Even in the deliberately pathological case of thousands of long options and very long prefixes, this is still expected to compile in under a second on a modern machine.

So yes, the compile-time checks are very fast, and they are expected to be *much* faster than the time it takes to compile the rest of your application.
