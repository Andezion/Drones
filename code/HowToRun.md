Если нужно скомпилировать то делаем из папки `/code`:
```bash
make run # собрать и запустить main.cpp
make run-camera_handle # собрать и запустить один пример (имя = имя файла без .cpp)
make run-light_handle
make examples # собрать все примеры, не запуская
make clean # удалить всё собранное
```

Бинарники будут лежать в папке `/code/bin`. Если нужно запустить бинарник, то делаем из папки `/code`:
```bash
./bin/main # запустить main.cpp
./bin/camera_handle # запустить один пример (имя = имя файла без .cpp)
```

Если мы хотим через CMake, то делаем из папки `/code`:
```bash
cmake -S . -B build/cmake # настройка, один раз
cmake --build build/cmake -j # собрать всё
cmake --build build/cmake --target camera_handle # собрать один пример
./build/cmake/Drones # запустить main
./build/cmake/examples/camera_handle # запустить пример
```

