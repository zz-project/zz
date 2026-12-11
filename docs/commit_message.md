# Commit Message Style

A git commit message should include various items which have to be formatted
and listed in the following order.

* One line summary prefixed with `[<area>]` where `area` is the name of the
  most nested directory touched by the change. If there are multiple
  directories touched by a change, pick the name for the directory which
  contains the most important or the core of the change. The one line summary,
  including the prefix `[<area>]`, should be at most 80 chars long. It should
  be as short as possible while not compromising the information it is trying
  to convey.
* Blank line.
* A brief description of the change in no more than five sentences.
* Blank line.
* A section titled "TESTED" under which each test command that was run to test
  the change should be listed.
* Blank line.
* An optional section titled "STYLE EXCEPTIONS". This section should be listed
  only if the change does not adhere to the required style or deviates from
  allowed idioms. Under this section, each style exception introduced by the
  commit should explained in detail in a bulleted list.
