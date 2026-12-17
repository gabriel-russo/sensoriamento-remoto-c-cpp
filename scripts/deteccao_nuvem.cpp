// Copyright (C) 2026 Gabriel Russo
// See end of file for extended copyright information.

#include "utils.hpp"
#include <iostream>

int main(int argc, char *argv[])
{

    if (argc < 5)
    {
        std::cerr << "./nuvem <r> <g> <b> <nir>" << std::endl;
        return 1;
    }

    GDALAllRegister();

    const std::filesystem::path r_path(argv[1]);
    const std::filesystem::path g_path(argv[2]);
    const std::filesystem::path b_path(argv[3]);
    const std::filesystem::path nir_path(argv[4]);

    std::unique_ptr<GDALDataset> r_ds = sr::open(r_path);
    std::unique_ptr<GDALDataset> g_ds = sr::open(g_path);
    std::unique_ptr<GDALDataset> b_ds = sr::open(b_path);
    std::unique_ptr<GDALDataset> nir_ds = sr::open(nir_path);

    const auto width = static_cast<size_t>(r_ds->GetRasterXSize());
    const auto height = static_cast<size_t>(r_ds->GetRasterYSize());

    std::vector<uint16_t> r_data(height * width, 0);
    std::vector<uint16_t> g_data(height * width, 0);
    std::vector<uint16_t> b_data(height * width, 0);
    std::vector<uint16_t> nir_data(height * width, 0);
    std::vector<uint8_t> mask_data(height * width, 0);

    const auto noData = static_cast<uint16_t>(r_ds->GetRasterBand(1)->GetNoDataValue());

    if (!sr::read(*r_ds, r_data.data(), 1, static_cast<int>(height), static_cast<int>(width), GDT_UInt16))
    {
        std::cerr << "ERROR: Banda vermelha." << std::endl;
        return 1;
    }

    if (!sr::read(*g_ds, g_data.data(), 1, static_cast<int>(height), static_cast<int>(width), GDT_UInt16))
    {
        std::cerr << "ERROR: Banda verde." << std::endl;
        return 1;
    }

    if (!sr::read(*b_ds, b_data.data(), 1, static_cast<int>(height), static_cast<int>(width), GDT_UInt16))
    {
        std::cerr << "ERROR: Banda azul." << std::endl;
        return 1;
    }

    if (!sr::read(*nir_ds, nir_data.data(), 1, static_cast<int>(height), static_cast<int>(width), GDT_UInt16))
    {
        std::cerr << "ERROR: Banda nir." << std::endl;
        return 1;
    }

    auto CI2_MAX = 0.0f;
    auto CI2_SUM = 0.0f;
    auto VALID_PIXELS_QTY = 0;

    for (size_t i = 0; i < width * height; i++)
    {
        const auto r_pixel = r_data[i];
        const auto g_pixel = g_data[i];
        const auto b_pixel = b_data[i];
        const auto nir_pixel = nir_data[i];

        if (r_pixel == noData || g_pixel == noData || b_pixel == noData || nir_pixel == noData)
        {
            continue;
        }

        const auto CI2 = (b_pixel + g_pixel + r_pixel + nir_pixel) / 4.0f;
        CI2_MAX = std::max(CI2_MAX, CI2);
        CI2_SUM += CI2;
        VALID_PIXELS_QTY += 1;
    }

    const auto CI2_AVG = CI2_SUM / static_cast<float>(VALID_PIXELS_QTY);
    const auto T1 = 1.0f;

    // T2 = média_CI2 + t2_coef * (máximo_CI2 - média_CI2)
    const auto T2 = CI2_AVG + 0.025f * (CI2_MAX - CI2_AVG);

    for (size_t i = 0; i < width * height; i++)
    {
        const auto r_pixel = r_data[i];
        const auto g_pixel = g_data[i];
        const auto b_pixel = b_data[i];
        const auto nir_pixel = nir_data[i];

        if (r_pixel == noData || g_pixel == noData || b_pixel == noData || nir_pixel == noData)
        {
            mask_data[i] = static_cast<uint8_t>(noData);
            continue;
        }

        const auto CI1 = 3.0f * nir_pixel / (b_pixel + g_pixel + r_pixel);
        const auto CI2 = (b_pixel + g_pixel + r_pixel + nir_pixel) / 4.0f;

        if (abs(CI1 - 1) < T1 && CI2 > T2)
        {
            mask_data[i] = 255;
            continue;
        }

        mask_data[i] = 0;
    }

    const std::filesystem::path dst_path("mask.tif");

    std::unique_ptr<GDALDataset> dst_ds = sr::copy_and_add_more_bands(*r_ds, dst_path, 1, GDT_Byte);

    auto dst_err = dst_ds->GetRasterBand(1)->RasterIO(GF_Write, 0, 0, static_cast<int>(width), static_cast<int>(height),
                                                      mask_data.data(), static_cast<int>(width),
                                                      static_cast<int>(height), GDT_Byte, 0, 0, nullptr);

    if (dst_err)
    {
        std::cerr << "ERROR: Failed to write to dst." << std::endl;
        return 1;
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
