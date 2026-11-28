# Native worker-pool regression test

From the repository root, with a C++17 compiler:

```sh
c++ -std=c++17 -Wall -Wextra -Werror -pthread \
  -Iapp/src/cpp/concurrent -Iapp/src/cpp/libcimbar/src/third_party_lib \
  app/src/cpp/concurrent/test/thread_pool_test.cpp -o /tmp/cfc-thread-pool-test
/tmp/cfc-thread-pool-test
```

This exercises the pool on the host; it is not an Android integration test.
