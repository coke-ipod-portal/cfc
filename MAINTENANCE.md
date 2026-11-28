# Maintenance review

## Completed

1. **High — worker stalls** (`app/src/cpp/concurrent/thread_pool.h`): work notifications could be lost when a worker had not yet entered its wait, and shutdown had the same race. Use a condition-variable predicate protected by the same mutex as queue accounting; exercise isolated submissions, queued work, restart and zero-worker fallback in the host regression test.
2. **High — decoder lifetime and data races** (`app/src/cpp/cfc-cpp/MultiThreadedDecoder.h`): destruction on a mode change could destroy the writer before the pool joined workers using it; mode and statistics were read and written concurrently. Stop the pool in the decoder destructor and use atomic values for those shared fields. Android integration still needs verification on device.

3. **High — stranded fountain frames and status races** (`app/src/cpp/libcimbar/src/lib/fountain/concurrent_fountain_decoder_sink.h`): a producer could enqueue after the active drain finished but before its lock was released, leaving the last frame unprocessed; counters also read mutable maps without a lock. Ensure each producer participates in a serialized drain and publish counters with the existing status snapshot. A host test exercises concurrent submissions and completion; this may increase contention when a sink callback is slow.

## Remaining

1. **High — failed save deletes received data** (`app/src/main/java/org/cimbar/camerafilecopy/MainActivity.java`): `onActivityResult` deletes the private temporary file even after a copy error. Preserve it and design a user-visible retry flow; verify cancellation, write failures and activity recreation on Android.
2. **High — native decoder concurrency audit** (`app/src/cpp/cfc-cpp/MultiThreadedDecoder.h`, `app/src/cpp/libcimbar/src/lib/encoder/Decoder.h`): the shared decoder is called by multiple workers. Verify all of its dependencies are safe for concurrent calls, ideally with Android stress tests and a race detector; avoid assuming the atomic statistics fix covers downstream code.
3. **Medium — build reproducibility** (`README.md`, `gradle.properties`, `app/build.gradle`): build instructions refer to OpenCV 4.5 while the checked-in path references 4.12 and the build requires specific Android tooling. Verify supported versions and document a clean setup on a machine with the SDK/NDK and the assets submodule.
