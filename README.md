# seasonswap (skeleton)

C++20 skeleton for a pixel color swap tool (green ↔ red)

## Build
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
