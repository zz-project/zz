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

## Targets

### Proto targets

- `@onnx//:onnx_proto`: `proto_library` for the generated ONNX ML proto2
  sources (`onnx-ml.proto`, `onnx-operators-ml.proto`, and `onnx-data.proto`).
- `@onnx//:onnx_proto3`: `proto_library` for the generated ONNX ML proto3
  sources (`onnx-ml-proto3.proto`, `onnx-operators-ml-proto3.proto`, and
  `onnx-data-proto3.proto`).
- `@onnx//:onnx_proto_cc`: `cc_proto_library` wrapping `@onnx//:onnx_proto`.
- `@onnx//:onnx_proto3_cc`: `cc_proto_library` wrapping `@onnx//:onnx_proto3`.

### C++ libraries

The ONNX project provides a helper/convenience library, for example, to check
and save model protos to file. This helper library can target either the proto2
protos or the proto3 protos. There are two separate `cc_library` targets, each
separately targetting proto2 and proto3.

- `@onnx//:onnx_cc`: The C++ convenience library targetting proto2.
- `@onnx//:onnx_cc`: The C++ convenience library targetting proto3.

## C++ tests

The ONNX C++ tests are exposed as individual Bazel `cc_test` targets in
`thirdparty/onnx/BUILD.onnx`. The same test sources are built against both C++
library variants:

- `@onnx//:onnx_cpp_tests`: tests linked against `@onnx:onnx_cc`.
- `@onnx//:onnx_cpp_proto3_tests`: tests linked against `@onnx:onnx_cc_proto3`.

Run all ONNX C++ tests (proto2 build):

```sh
bazel test @onnx//:onnx_cpp_tests
```

Run all ONNX C++ tests (proto3 build):

```sh
bazel test @onnx//:onnx_cpp_proto3_tests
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
