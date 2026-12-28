#include "goes/goes.hpp"
#include <iostream>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <dataset path>" << std::endl;
        return 1;
    }

    GDALAllRegister();

    std::filesystem::path ds_path(argv[1]);

    if (!std::filesystem::exists(ds_path)) {
        std::cerr << "Você passou o caminho para o arquivo corretamente?" << std::endl;
        return 1;
    }

    auto g = Goes::Band(ds_path);

    std::cout << "Processando o arquivo: " << g.getFilename() << std::endl
            << "Ano: " << g.getYear() << std::endl
            << "Dia: " << g.getDay() << std::endl
            << "Horas: " << g.getHours() << std::endl
            << "Minutos: " << g.getMinutes() << std::endl
            << "Segundos: " << g.getSeconds() << std::endl
            << "Kappa0: " << g.getKappa0() << std::endl
            << "Planck FK1: " << g.getPlanckFk1() << std::endl
            << "Planck FK2: " << g.getPlanckFk2() << std::endl
            << "Planck BC1: " << g.getPlanckBc1() << std::endl
            << "Planck BC2: " << g.getPlanckBc2() << std::endl
            << std::endl;

    g.process();

    return 0;
}
