# Bibliotecas externas

Coloque aqui bibliotecas de terceiros que forem incorporadas ao projeto
(codigo-fonte, headers ou binarios). O diretorio ja faz parte do include path
publico do target `goes_core`.

Exemplo de uso:

```text
libs/
└── minha_lib/
    ├── include/
    └── src/
```

Para compilar uma biblioteca incorporada, adicione o diretorio dela no
`CMakeLists.txt` principal com `add_subdirectory(libs/minha_lib)` ou liste os
arquivos diretamente em `goes_core`.
