## Summary

<!-- Concise summary of the change and why it is needed. -->

Closes #

## Acceptance Criteria

- [ ] <!-- Criterion 1 -->
- [ ] <!-- Criterion 2 -->

## Verification

### Platforms tested
- [ ] Windows
- [ ] Linux

### Commands run
```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

<!-- Include screenshots or recordings for UI changes. -->

## Checklist

- [ ] Branch follows `type/issue-short-name` and targets `main` via PR
- [ ] Commits follow Conventional Commits (e.g. `feat:`, `fix:`, `refactor:`, `test:`, `docs:`)
- [ ] All acceptance criteria are met
- [ ] New or updated UI strings provide both English and Turkish using `tr2(...)`
- [ ] Automated tests added/updated and passing (`ctest --preset release`)
- [ ] `.sprixion` file compatibility checked (save/load round-trip verified, backward compatibility or migration impact documented if affected)
