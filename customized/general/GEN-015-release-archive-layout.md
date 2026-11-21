# GEN-015 Better-TDL release archive layout

Status: **In progress** (implemented; end-to-end release build pending)

## Goal

Name release archives with the Better-TDL versioning scheme and keep every release
artifact in one folder instead of the upstream download/previous-version siblings:

```text
ToDoList_Release\<version>\Better-TDL-v<version>-<label>.zip
ToDoList_Release\<version>\Better-TDL-v<version>-<label>.7z
```

For example `ToDoList_Release\1.0.0\Better-TDL-v1.0.0-Beta.zip` and
`...\Better-TDL-v1.0.0-Beta.7z`.

## Upstream starting point

- `BuildReleaseZip.bat` wrote `todolist_exe_.zip` to `..\ToDoList_Downloads\Latest`, then
  copied it to `..\ToDoList_Prev\<TDL_PREV_VERSION>\ToDoList_exe.<version>._.zip`.
- The archive name and folder ignored the Better-TDL product name and used the upstream
  `TDL_PREV_VERSION` (default `9.3`).
- `BuildCodeZip.bat` wrote source zips to the same `ToDoList_Prev` folder.
- `BuildRelease.bat` opened `ToDoList_Downloads\Latest` after packaging.

## Design

- `FindTools.bat` resolves:
  - `TDL_RELEASE` = `..\ToDoList_Release`
  - `TDL_RELEASE_VERSION` = first line of `version.txt` (the last released version, e.g.
    `1.0.0`)
  - `TDL_RELEASE_LABEL` = `Beta`, overridable from the environment
- `BuildReleaseZip.bat` builds the archive directly in
  `TDL_RELEASE\TDL_RELEASE_VERSION` as `Better-TDL-v<version>-<label>.zip`, so the old
  copy-to-downloads and move-to-previous steps are gone. The finished zip is then extracted
  to `_7zstage` and repacked in a single solid pass with Ultra compression
  (`-mx=9 -ms=on`) as `Better-TDL-v<version>-<label>.7z`; adding files one at a time would
  produce many small blocks and a much larger archive.
- `BuildCodeZip.bat` writes `Better-TDL-v<version>-<label>-src-Core.zip` and
  `...-src-Plugins.zip` to the same version folder.
- `BuildRelease.bat` opens the version folder after packaging.
- Symbol zips keep their existing `ToDoList_Symbols\<full-version>.zip` location; they
  use the four-component executable version, not the release version.

## Files touched

- `FindTools.bat`
- `BuildReleaseZip.bat`
- `BuildCodeZip.bat`
- `BuildRelease.bat`
- `docs/BUILDING.md`

## Risks

- `TDL_RELEASE_VERSION` comes from `version.txt`, so that file must be updated before a
  release; the executable's fourth component is intentionally not part of the folder or
  file name.
- `TDL_RELEASE_LABEL` is independent of the `SpecialBuild` value in
  `Core/ToDoList/ToDoList.rc`; change both when the release label changes.
- Existing scripts or shortcuts that expect `ToDoList_Downloads\Latest` or
  `ToDoList_Prev\<version>` must point at `ToDoList_Release\<version>` instead.

## Test notes

- Review the generated paths printed by `BuildReleaseZip.bat` (`OUTZIP`) and
  `BuildCodeZip.bat`.
- Run a full release build and confirm the archive names and the single version folder.
