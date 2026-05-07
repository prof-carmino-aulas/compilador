cmake -S . -B build -G Ninja
cmake --build build

mkdir build
cd build
cmake ..
cmake --build .

