# Native worker-pool regression test

From the repository root, with a C++17 compiler:

```sh
c++ -std=c++17 -Wall -Wextra -Werror -pthread \
  -Iapp/src/cpp/concurrent -Iapp/src/cpp/libcimbar/src/third_party_lib \
  app/src/cpp/concurrent/test/thread_pool_test.cpp -o /tmp/cfc-thread-pool-test
/tmp/cfc-thread-pool-test
```

This exercises the pool on the host; it is not an Android integration test.

The fountain sink regression test can also be built on an x86-64 host using
its vendored Wirehair sources (the native architecture flag follows Wirehair's
own CMake configuration):

```sh
c++ -std=c++17 -O1 -march=native -DZSTD_STATIC_LINKING_ONLY -pthread \
  -Iapp/src/cpp/libcimbar/src/lib -Iapp/src/cpp/libcimbar/src/third_party_lib \
  -Iapp/src/cpp/libcimbar/src/third_party_lib/wirehair/include \
  -Iapp/src/cpp/libcimbar/src/third_party_lib/zstd \
  app/src/cpp/concurrent/test/fountain_sink_test.cpp \
  app/src/cpp/libcimbar/src/third_party_lib/wirehair/{wirehair.cpp,gf256.cpp,WirehairCodec.cpp,WirehairTools.cpp} \
  -o /tmp/cfc-fountain-sink-test
/tmp/cfc-fountain-sink-test
```

The completion queue test has no external dependencies:

```sh
c++ -std=c++17 -Wall -Wextra -Werror -Iapp/src/cpp/cfc-cpp \
  app/src/cpp/concurrent/test/completed_files_test.cpp -o /tmp/cfc-completed-files-test
/tmp/cfc-completed-files-test
```

The storage failure regression test uses Wirehair and the host zstd shared
library (on Linux, including `/dev/full` for a write-failure test):

```sh
c++ -std=c++17 -O1 -march=native -DZSTD_STATIC_LINKING_ONLY -pthread \
  -Iapp/src/cpp/libcimbar/src/lib -Iapp/src/cpp/libcimbar/src/third_party_lib \
  -Iapp/src/cpp/libcimbar/src/third_party_lib/wirehair/include \
  -Iapp/src/cpp/libcimbar/src/third_party_lib/zstd \
  app/src/cpp/concurrent/test/fountain_store_test.cpp \
  app/src/cpp/libcimbar/src/third_party_lib/wirehair/{wirehair.cpp,gf256.cpp,WirehairCodec.cpp,WirehairTools.cpp} \
  -l:libzstd.so.1 -o /tmp/cfc-fountain-store-test
/tmp/cfc-fountain-store-test
```
