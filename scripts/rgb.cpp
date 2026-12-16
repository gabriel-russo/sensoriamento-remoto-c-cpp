// Copyright (C) 2025 Gabriel Russo
// See end of file for extended copyright information.

#include "utils.hpp"
#include <iostream>

int main(int argc, const char *argv[])
{
    if (argc < 2)
    {
        std::cout << "Especificar parametros <r> <g> <b>" << std::endl;
        return 1;
    }

    // Registrar drivers para leitura de dados
    GDALAllRegister();

    const std::filesystem::path banda_r(argv[1]);

    const std::filesystem::path banda_g(argv[2]);

    const std::filesystem::path banda_b(argv[3]);

    std::unique_ptr<GDALDataset> r_ds = sr::open(banda_r);
    std::unique_ptr<GDALDataset> g_ds = sr::open(banda_g);
    std::unique_ptr<GDALDataset> b_ds = sr::open(banda_b);

    if (!r_ds || !g_ds || !b_ds)
    {
        std::cout << "Erro ao ler dataset!" << std::endl;
        return 1;
    }

    const std::filesystem::path multispectral("multispectral.tif");

    auto dtype = r_ds->GetRasterBand(1)->GetRasterDataType();

    std::unique_ptr<GDALDataset> out_ds = sr::copy_and_add_more_bands(*r_ds, multispectral, 3, dtype);

    if (!sr::copy_data(*r_ds, *out_ds, 1, 1, dtype))
    {
        std::cout << "Erro ao ler copiar dados do vermelho!" << std::endl;
        return 1;
    }

    if (!sr::copy_data(*g_ds, *out_ds, 1, 2, dtype))
    {
        std::cout << "Erro ao ler copiar dados do verde!" << std::endl;
        return 1;
    }

    if (!sr::copy_data(*b_ds, *out_ds, 1, 3, dtype))
    {
        std::cout << "Erro ao ler copiar dados do azul!" << std::endl;
        return 1;
    }

    return 0;
}

// MIT License
//
// Copyright (C) 2025 Gabriel Russo
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
