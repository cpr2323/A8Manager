# Regression probes

These are repository-hosted versions of the temporary parser/CV and stereo split
probes used while validating the PR. They reconstruct the same checks, with
additional diagnostic-type, recovery, sample-rate, and finite-sample assertions.
They compile the real application implementation, use the pinned JUCE/oolib
submodules, and need neither an Assimil8or nor external sample files. Application
logging is stubbed out. These are focused regression probes, not a full test suite
or GUI/threading stress tests.

From the project root:

```sh
git submodule update --init --recursive
cmake -S . -B cmake_build -DCMAKE_BUILD_TYPE=Debug -DA8MANAGER_BUILD_TESTS=ON
cmake --build cmake_build --config Debug --target A8ManagerRegressionTests
ctest --test-dir cmake_build -C Debug --output-on-failure
```

The `--config`/`-C` options also select Debug for multi-configuration generators
such as Visual Studio. Tests are disabled by default; normal application builds
are unchanged. The probes were verified on macOS and Windows (Visual Studio); Linux
has not been verified. They do not open an application window or audio device.

CTest registers four tests, each with a 60-second timeout. Use `ctest --test-dir
cmake_build -C Debug -V` for detailed output or add `-R ParserCvRegression` /
`-R StereoSplitRegression` / `-R SampleStagingRegression` / `-R ValidatorRenameRegression`
to select one test. Failed checks return a nonzero exit code, including in Release builds.

- **ParserCvRegression:** unknown parameters at global, preset, channel, and zone
  scopes produce diagnostics without losing the scope of subsequent known
  parameters. The same parser is reused 100 times, including a zone-to-channel
  transition. Checks `CV A` to `0A` normalization for Zones CV, `CV B` to `0B`
  normalization in CV/amount formatting, a missing CV/amount delimiter, and error
  reset/recovery on the next parse.
- **StereoSplitRegression:** generates 16-bit and 24-bit, 48 kHz stereo WAVs with
  different left/right signals and 8,193 samples per channel, then calls
  `AudioManager::splitStereoIntoTwoMono()`. Checks both mono outputs' channel
  counts, exact lengths, bit depths, sample rates, and every sample (including the
  tails). Comparisons allow one PCM quantization step plus a 10% margin for float
  re-encoding, not arbitrary waveform differences. Generated files use unique
  temporary names and are removed on normal completion or a failed assertion.

The stereo content checks catch the original byte-count bug: copying 16-/24-bit
file-sized byte counts from a float buffer leaves part of each output channel
uncopied. Merely checking output file existence and length would miss it.

- **SampleStagingRegression:** calls `AudioManager::stageSampleForPreset()`, which
  copies or converts a sample into the preset folder when it is assigned to a zone,
  using generated WAV (16-bit and 32-bit float) and AIFF files in a unique temporary
  folder. Checks that files from outside the preset folder are never modified or
  removed, that a float WAV in the preset folder is converted in place without losing
  its audio, that a converted AIFF in the preset folder is removed only through the
  `removeOriginal` callback (the tests record it instead of using the Recycle Bin),
  that a different file of the same name is never overwritten, that assigning the
  same sample twice reuses the identical file, that unreadable files are reported
  with nothing left behind, and (Windows only) that the preset folder is recognised
  when its path is spelled with different case. These cases caught source files being
  deleted and in-place conversions being truncated in the logic that
  `EditManager::assignSamples()` used before.
- **ValidatorRenameRegression:** calls `FixerHelpers::autoRename()`, which the
  validator window's Auto Rename and Auto Rename All use, on a folder with a name
  longer than 31 characters and a sample in it with a name longer than 47, used by
  zones of two presets. The folder is listed first, as the validator may list it.
  Checks that the folder's new name has at most 31 characters, that the sample is
  renamed inside the renamed folder, and that the presets' zones use the new name
  while their other zones are unchanged. Then checks that
  `FixerHelpers::renameSample()` renames nothing, and leaves the preset as it was,
  when a preset that uses the sample has lines that can not be read.
