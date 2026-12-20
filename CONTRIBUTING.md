# Contributing

Please combine several small, independent fixes into one branch and one pull request. Do not open a separate branch and pull request for every small fix: it creates unnecessary review traffic and makes the review queue harder to follow.

Use separate branches and pull requests only for large changes that should be discussed and reviewed on their own, for example a new image format or backend, a large refactoring, or a change with a significant compatibility impact.

Review follow-ups should go into the same branch and pull request unless they are substantial enough to stand on their own. Keep each pull request self-contained: include the tests for the fix and do not mix in unrelated changes.

## Tests

- Put tests in `TestAPI/`; new source files are picked up by the CMake glob.
- Add a regression test for every fix and tests for new behavior.
- Test source names are capitalized; use `TEST`/`TEST_F` directly, not `testSomething` wrappers.
- Guard plugin and external-library tests with the matching `#if FREEIMAGE_WITH_...` and `#endif`.
- For malformed or truncated in-memory loader tests, use `loadLimited()` and `getFileTypeLimited()` from `TestAPI/TestSuite.h`; they stop the test if a loader keeps reading. Do not use them for large valid images.
- See `TEST(IFF, ChunkSize)` in `TestAPI/TestIFF.cpp` for a guarded loader test.
- Run the relevant tests before submitting a change.

## Code style

- Match the style of the file you edit: indentation, braces, naming and comments.
- Write code, comments and commit messages in English.
