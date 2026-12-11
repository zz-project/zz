# C++ Style

Use Google C++ style: https://google.github.io/styleguide/cppguide.html.

## Namespace exception

For C++ components defined in the `zz/base` directory, the fully qualified
namespace should not include the nested `base` component.

## Formatting

To ensure that a C++ source file follows the C++ style, run the following:

```
bazel build @llvm_toolchain//:clang-format
./bazel-bin/external/toolchains_llvm++llvm+llvm_toolchain/clang-format -i relative/path/to/file
```

## Idioms

* We restrict the C++ standard to C++23 or lower.
* Use the `Result` type from `zz/base/result.h` to return success values or
  errors.
* Use of exceptions is only allowed in consteval functions.
* Do not use exceptions in any other context. If there is dependency on code
  that uses exceptions, then calls to functions/methods which can throw
  exceptions should be wrapped with try-catch blocks. The error reported by the
  exception should be immediately converted to `zz::Result` value.
* Prefer using early return over nested conditionals.
* Return values from functions instead of using output arguments. See
  https://abseil.io/tips/176 for more information.
* Do not use `std::shared_ptr` values unless there is no other alternate. If
  `std::shared_ptr` has to be used, then clearly explain why in the form of
  inline code comments and in the commit messages.
