# Release checklist

1. Review the milestone, remaining risks and compatibility notes. Use patch versions for fixes and minor versions for planned features during 0.x. Keep the project format version separate.
2. Align the version in CMake, the application and the About dialog. Update the changelog. Require passing PR checks and record manual QA on Windows and Linux.
3. Run [Desktop packages](../../.github/workflows/packages.yml) manually on the candidate branch. Record the run URL and exact commit. Packaging also runs on v-prefixed tag pushes.
4. Verify the Windows installer, extracted portable ZIP and Linux AppImage start independently. Open the examples, edit pixels, undo, save to a new path, reopen and export. Keep originals untouched.
5. With release approval, publish only tested artifacts against the verified commit. Include installation instructions, limitations and compatibility notes. Confirm the tag, asset names and GitHub digests. Keep the previous release available.
6. For a regression, document the affected versions, direct users to a known good build and ship a new patch through review. Preserve published version tags.
