conan install . --build=missing -s build_type=Release
conan install . --build=missing -s build_type=Debug
cmake --preset app-config-base
cmake --build --preset Release
cmake --build --preset Debug
cmake --build --preset Release --target DeployQt
cmake --build --preset Debug --target DeployQt