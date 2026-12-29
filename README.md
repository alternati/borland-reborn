# Checks of the decompiler on GitHub's runners

This branch only runs the checks of `tc101/inverse` (the default branch of this repository), in ten parts. They need files that
cannot be published, so they come from a private repository, encrypted with [age](https://age-encryption.org), after the pattern of
Exhume's `docs/ci-bundle.md`. The log has exit codes and counts only, and the results are encrypted for the owner. What is opened is deleted at the
end of each part. A run starts when `round.txt` changes.
