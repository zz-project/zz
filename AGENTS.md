# Rules for repo wide code style and idioms

## Build system

Bazel is the build system used by everything in the repo without exceptions.
See https://bazel.build/ for information about bazel. Execute all bazel commands
from the repo root directory.

## Style Guides

Read the applicable guides in full before making changes. Read the commit
message guide before committing.

* [License headers](docs/license_header.md) - when creating files
* [C++ style](docs/cpp_style.md) - when changing C++ files
* [Python style](docs/python_style.md) - when changing Python files
* [Markdown style](docs/markdown_style.md) - when changing Markdown files
* [Commit message style](docs/commit_message.md) - before committing

## Testing

### Adding tests

New tests have to be added under the following circumstances:

* A bug is being fixed: In this case, a test which would fail if the bug is
  not fixed has to be added. In other words, a test to verify that the code
  actually fixes the bug has to be added.
* A new feature is added: In this case, tests which test the new feature
  have to be added. Tests which cover all of the new or modified code paths
  should be added.

### Running tests

If code is being modified, then run all of the associated tests and include
a report of those tests in the commit message. See the commit message style
for more information on how to add test report in a commit message.
