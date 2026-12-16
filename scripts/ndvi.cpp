// Copyright (C) 2026 Gabriel Russo
// See end of file for extended copyright information.

#include <filesystem>
#include <iostream>
#include <memory>
#include <vector>
#include <gdal/gdal_priv.h>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

static std::unique_ptr<GDALDataset> open(const std::filesystem::path &raster_path) noexcept
{
    GDALDataset *ds = GDALDataset::FromHandle(GDALOpen(raster_path.c_str(), GA_ReadOnly));

    if (!ds)
    {
        return std::unique_ptr<GDALDataset>(nullptr);
    }

    return std::unique_ptr<GDALDataset>(ds);
}

static std::unique_ptr<GDALDataset> copy_and_add_more_bands(GDALDataset &src, std::filesystem::path &dst,
                                                            const int &count, GDALDataType &&dtype) noexcept
{
    if (count < 1)
    {
        return std::unique_ptr<GDALDataset>(nullptr);
    }

    /* Criando novo dataset a partir do src */
    GDALDriver *driver = src.GetDriver();

    std::unique_ptr<GDALDataset> dst_ds(
        driver->Create(dst.c_str(), src.GetRasterXSize(), src.GetRasterYSize(), count, dtype, nullptr));

    if (!dst_ds)
    {
        return std::unique_ptr<GDALDataset>(nullptr);
    }

    /*  Georreferenciamento */
    double geotransform[6];
    src.GetGeoTransform(geotransform);
    dst_ds->SetSpatialRef(src.GetSpatialRef());
    dst_ds->SetGeoTransform(geotransform);

    /* NoData para cada nova banda */
    double noData = src.GetRasterBand(1)->GetNoDataValue();

    for (int i = 1; i <= count; i++)
    {
        dst_ds->GetRasterBand(i)->SetNoDataValue(noData);
    }

    return dst_ds;
}

static void enhance(std::vector<uint16_t> &img) noexcept
{
    cv::Mat src = cv::Mat(1, static_cast<int>(img.size()), CV_16UC1, img.data());

    cv::Mat dst;

    auto clahe = cv::createCLAHE(40, cv::Size(7, 1));

    clahe->apply(src, dst);

    dst.copyTo(src);
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        return 1;
    }

    GDALAllRegister();

    std::filesystem::path red(argv[1]);

    if (!std::filesystem::is_regular_file(red))
    {
        return 1;
    }

    std::filesystem::path nir(argv[2]);

    if (!std::filesystem::is_regular_file(nir))
    {
        return 1;
    }

    std::unique_ptr<GDALDataset> r_ds = open(red);
    std::unique_ptr<GDALDataset> nir_ds = open(nir);

    if (!r_ds || !nir_ds)
    {
        return 1;
    }

    std::filesystem::path dst("ndvi.tif");

    std::unique_ptr<GDALDataset> ndvi_ds = copy_and_add_more_bands(*r_ds, dst, 1, GDT_Float32);

    if (!ndvi_ds)
    {
        std::cerr << "Error ao criar dataset do ndvi" << std::endl;
        return 1;
    }

    /* Processando NDVI */
    const auto width = static_cast<size_t>(r_ds->GetRasterXSize());
    const auto height = static_cast<size_t>(r_ds->GetRasterYSize());

    std::vector<uint16_t> r_data(width, 0);

    std::vector<uint16_t> nir_data(width, 0);

    std::vector<float> out_data(width, 0);

    for (size_t i = 0; i < height; i++)
    {
        auto r_err = r_ds->GetRasterBand(1)->RasterIO(GF_Read,
                                                      0,                       // offset X
                                                      static_cast<int>(i),     // offset y
                                                      static_cast<int>(width), // largura da janela
                                                      1,                       // altura janela
                                                      r_data.data(),           // buffer de destino
                                                      static_cast<int>(width), // largura do buffer
                                                      1,                       // altura do buffer
                                                      GDT_UInt16,              // tipo dos dados no buffer
                                                      0, 0, nullptr);

        if (r_err)
        {
            std::cerr << r_err << std::endl;
            return 1;
        }

        enhance(r_data);

        auto nir_err =
            nir_ds->GetRasterBand(1)->RasterIO(GF_Read, 0, static_cast<int>(i), static_cast<int>(width), 1,
                                               nir_data.data(), static_cast<int>(width), 1, GDT_UInt16, 0, 0, nullptr);

        if (nir_err)
        {
            std::cerr << nir_err << std::endl;
            return 1;
        }

        enhance(nir_data);

        for (size_t j = 0; j < width; j++)
        {
            const auto r_pixel = static_cast<float>(r_data[j]);
            const auto nir_pixel = static_cast<float>(nir_data[j]);

            if (r_pixel + nir_pixel != 0.0f)
            {
                out_data[j] = (nir_pixel - r_pixel) / (nir_pixel + r_pixel);
                continue;
            }

            out_data[j] = nir_pixel - r_pixel;
        }

        auto ndvi_err = ndvi_ds->GetRasterBand(1)->RasterIO(GF_Write, 0, static_cast<int>(i), static_cast<int>(width),
                                                            1, out_data.data(), static_cast<int>(width), 1, GDT_Float32,
                                                            0, 0, nullptr);

        if (ndvi_err)
        {
            std::cerr << ndvi_err << std::endl;
            return 1;
        }
    }

    return 0;
}

// MIT License
//
// Copyright (C) 2026 Gabriel Russo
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
