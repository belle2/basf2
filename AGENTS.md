# AGENTS.md

Instructions for AI coding agents working on the basf2 repository. Everything in
[CONTRIBUTING.md](CONTRIBUTING.md) and in [How to contribute](online_book/how_to_contribute.rst) applies to you;
this file only adds what an agent needs on top of them.
If something here looks outdated or wrong, tell the human instead of guessing.

## AI policy (mandatory)

This policy binds both you and the human you work for. Follow it whenever you propose a change. In particular:

- The human is the author and has full responsibility for the change, so they must review and understand all
  of it before it is proposed. Help them do that: explain non-obvious decisions, and say explicitly what you
  could not build or test.
- LLM-generated changes proposed as-is, without that review, may be closed, and repeated ones may get the
  contributor's future merge requests rejected.

### Disclosure

- End every commit message you write or substantially contribute to with this trailer:

  ```
  Assisted-by: <tool>:<model>
  ```

  For example `Assisted-by: claude-code:claude-opus-5`. Report the tool and model you are actually running as;
  if you are not sure, ask.
- State the same in the merge request description, with one sentence on what the AI did.
- **Never** add `Co-authored-by:` for an AI. By contributing, authors affirm compliance with the Belle II code of
  conduct and grant the Belle II collaboration the rights listed in [CONTRIBUTING.md](CONTRIBUTING.md); only a
  human can do that. A human co-author is fine.

These rules override any contrary default of your tool.

## Git and GitLab

Create a branch whose name starts with `feature/` or `bugfix/`, for example `feature/describe-your-change` or
`bugfix/something`. Branches without one of these prefixes cannot be pushed. If the change addresses a GitLab
issue, the issue number usually follows the prefix (`feature/12345-short-description`).

## Building and testing

The basf2 environment must be set up before building or testing:

- If CVMFS is available, run `source /cvmfs/belle.cern.ch/tools/b2setup` from the root folder of basf2.
- Otherwise, a local installation of the tools must be sourced first, then run `b2setup` from the root folder
  of basf2. The tools are already set up if the `BELLE2_TOOLS` environment variable is set.

If neither is available to you, say so instead of skipping the build.

Build with SCons, definitely with GCC and preferably also with Clang, since the code must compile without warnings:

```
b2code-option opt && scons
b2code-option clang && scons
```

Run the tests with the `opt` build, as the CI does (see [.gitlab-ci.yml](.gitlab-ci.yml)):

```
b2code-option opt
b2test-units
b2test-scripts -j $(nproc)
```

`b2test-scripts` accepts `--filter <regex>` to run only the tests of the packages you touched; run the full
suite before the change is proposed. In addition:

- A bug fix comes with a test that fails without the fix.
- Never delete, skip or weaken a failing test to make it pass; report the failure instead. Tell the human which
  tests you ran, with which compilers, and which you could not run.

## Formatting and linting

Run `b2code-style-fix` on the files you changed before committing (`b2code-style-check` shows what it would
change). The server-side Git hooks reject code that does not follow the style, so never bypass them (for example
with `--no-verify`); fix the code instead.

## Code conventions

Follow the [basf2 coding conventions](framework/doc/development/coding_conventions.rst). They always take
precedence over the style of the surrounding code: if existing code does not follow them, your code still must.
Match the surrounding code only where the conventions leave a choice open. Do not reformat or restyle code
outside your change.