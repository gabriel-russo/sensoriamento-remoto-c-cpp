# goes

Processamento de dados GOES em C++17 com GDAL e netCDF.

## Dependencias

```bash
sudo apt install build-essential cmake libgdal-dev libnetcdf-c++4-dev
```

- GDAL >= 3.0 (lido via `find_package(GDAL)`)
- netCDF C++ / netcdf-cxx4 (lido via `cmake/FindNetCDFCXX.cmake`)

## Estrutura

```text
goes/
├── CMakeLists.txt
├── cmake/                  # modulos CMake auxiliares
├── includes/goes/          # headers publicos
├── src/                    # codigos-fonte e main()
├── libs/                   # bibliotecas externas incorporadas
└── tests/                  # testes registrados no CTest
```

## Compilar

```bash
cmake -S . -B build
cmake --build build -j
```

O executavel e gerado em `build/goes`.

## Testes

```bash
ctest --test-dir build --output-on-failure
```

Os testes validam a versao do projeto, a leitura/escrita de um GeoTIFF via GDAL
e a criacao/leitura de um arquivo netCDF.

## Opcoes

| Opcao               | Padrao | Descricao                     |
|---------------------|--------|-------------------------------|
| `GOES_BUILD_APP`    | `ON`   | Compila o executavel `goes`   |
| `GOES_BUILD_TESTS`  | `ON`   | Compila e registra os testes  |
