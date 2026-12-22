# ONNX (third-party)

This directory contains Bazel overlay/build files for building ONNX from source
as an external Bazel repository (`@onnx`).

## Pinned version

- Repository: `https://github.com/onnx/onnx.git`
- Pinned commit: `1cdc48478a72bc507b0a1efce4188383ce28b22e`
- Release tag: `rel-1.24.0` (ONNX 1.24.0)

The pin is defined in `MODULE.bazel` via `git_repository(...)` with
`build_file = "//thirdparty/onnx:BUILD.onnx"`.

## Proto syntax

ONNX's upstream proto sources (for example `onnx/onnx.in.proto`) use
`syntax = "proto2";`. The Bazel build in this repo generates the ONNX proto
files from those `.in.proto` sources and compiles them with protobuf/cc rules
(`proto_library` + `cc_proto_library`).

## C++ tests

The ONNX C++ tests are exposed as individual Bazel `cc_test` targets in
`thirdparty/onnx/BUILD.onnx`, and are grouped by the `@onnx//:onnx_cpp_tests`
test suite.

Run all ONNX C++ tests:

```sh
bazel test @onnx//:onnx_cpp_tests
```

Run a single ONNX C++ test:

```sh
bazel test @onnx//:schema_registration_test --test_output=errors
```

### Known/expected failure

`@onnx//:schema_registration_test` currently fails in this Bazel setup.

Reason: the test expects the ONNX schema registry to already be in the default
"all schemas loaded" state (`GetLoadedSchemaVersion() == 0`) at process start,
but static schema registration is lazy and happens when the schema map is first
accessed. Upstream runs these C++ tests in a single gtest binary, while this
repo builds them as separate `cc_test` targets, so process-local registry state
is not shared across tests.
