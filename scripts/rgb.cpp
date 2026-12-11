// Copyright (C) 2025 Gabriel Russo
// See end of file for extended copyright information.

#include <errno.h>
#include <gdal/gdal_priv.h>
#include <iostream>
#include <memory>

static void show_info(GDALDataset &ds) noexcept
{
    printf("---> Informações do Driver:\n Nome curto: %s | Nome longo: %s\n", ds.GetDriver()->GetDescription(),
           ds.GetDriver()->GetMetadataItem(GDAL_DMD_LONGNAME));

    printf("---> Estrutura:\n Linhas: %d | Colunas: %d | Bandas: %d\n | Dtype: %d\n", ds.GetRasterXSize(),
           ds.GetRasterYSize(), ds.GetRasterCount(), ds.GetRasterBand(1)->GetRasterDataType());

    // Chamada do método pra pegar o SRC pode retornar nulo, cuidado.
    printf("---> SRC: %s\n", ds.GetProjectionRef());
}

static std::unique_ptr<GDALDataset> open(const char &raster_path) noexcept
{
    GDALDataset *ds = GDALDataset::FromHandle(GDALOpen(&raster_path, GA_ReadOnly));

    if (!ds)
    {
        return std::unique_ptr<GDALDataset>(nullptr);
    }

    return std::unique_ptr<GDALDataset>(ds);
}

static int copy_data_to_band(GDALDataset &in, GDALDataset &out, int band_n) noexcept
{

    auto *in_band = in.GetRasterBand(1);

    auto *out_band = out.GetRasterBand(band_n);

    std::vector<GInt16> data[in.GetRasterXSize()];

    for (int i = 0; i < in.GetRasterYSize(); i++)
    {
        auto err_in = in_band->RasterIO(GF_Read, 0, i, in.GetRasterXSize(), 1, data, in.GetRasterXSize(), 1, GDT_Int16,
                                        0, 0, nullptr);

        if (err_in)
            return 0;

        auto err_out = out_band->RasterIO(GF_Write, 0, i, in.GetRasterXSize(), 1, data, in.GetRasterXSize(), 1,
                                          GDT_Int16, 0, 0, nullptr);

        if (err_out)
            return 0;
    }

    return 1;
}

int main(int argc, const char *argv[])
{
    if (argc < 2)
    {
        std::cout << "Especificar parametros <r> <g> <b>" << std::endl;
        return 1;
    }

    // Registrar drivers para leitura de dados
    GDALAllRegister();

    const char *banda_r = argv[1];

    const char *banda_g = argv[2];

    const char *banda_b = argv[3];

    std::unique_ptr<GDALDataset> r_ds = open(*banda_r);
    std::unique_ptr<GDALDataset> g_ds = open(*banda_g);
    std::unique_ptr<GDALDataset> b_ds = open(*banda_b);

    if (!r_ds || !g_ds || !b_ds)
    {
        std::cout << "Erro ao ler dataset!" << std::endl;
        return 1;
    }

    std::cout << "========= Informações da banda vermelha =========" << std::endl;
    show_info(*r_ds);

    std::cout << "========= Informações da banda verde =========" << std::endl;
    show_info(*g_ds);

    std::cout << "========= Informações da banda azul =========" << std::endl;
    show_info(*b_ds);

    std::cout << "Criando dataset multiespectral" << std::endl;

    const std::unique_ptr<GDALDriver> driver(r_ds->GetDriver());

    std::unique_ptr<GDALDataset> out_ds(
        driver->Create("multiespectral.tif", r_ds->GetRasterXSize(), r_ds->GetRasterYSize(), 3, GDT_Int16, nullptr));

    out_ds->SetSpatialRef(r_ds->GetSpatialRef());

    double geotransform[6];

    r_ds->GetGeoTransform(geotransform);

    out_ds->SetGeoTransform(geotransform);

    double noDataValue = r_ds->GetRasterBand(1)->GetNoDataValue();

    out_ds->GetRasterBand(1)->SetNoDataValue(noDataValue);
    out_ds->GetRasterBand(2)->SetNoDataValue(noDataValue);
    out_ds->GetRasterBand(3)->SetNoDataValue(noDataValue);

    if (!copy_data_to_band(*r_ds, *out_ds, 1))
    {
        std::cout << "Erro ao ler copiar dados do vermelho!" << std::endl;
        return 1;
    }

    if (!copy_data_to_band(*g_ds, *out_ds, 2))
    {
        std::cout << "Erro ao ler copiar dados do verde!" << std::endl;
        return 1;
    }

    if (!copy_data_to_band(*b_ds, *out_ds, 3))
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
