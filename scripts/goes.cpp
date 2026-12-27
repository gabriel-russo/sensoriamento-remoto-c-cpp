// Copyright (C) 2026 Gabriel Russo
// See end of file for extended copyright information.

#include "io.hpp"
#include <filesystem>
#include <gdal/gdal_priv.h>
#include <gdal/gdalwarper.h>
#include <netcdf>
#include <string_view>

// try {
//     const netCDF::NcGroupAtt att = this->data->getAtt("dataset_name");
//     att.getValues(this->filename);
// } catch (netCDF::exceptions::NcException &e) {
//     std::cerr << e.what() << std::endl;
//     this->anyError = true;
// }

class GoesBand
{
    constexpr static double ONE_DEGREE_AS_METERS = 111194.9266445587375;

    std::filesystem::path file_path;
    std::unique_ptr<netCDF::NcFile> nc;
    std::unique_ptr<GDALDataset> rad;
    std::vector<double> data;
    int width = 0;
    int height = 0;
    double noData = 0.0;
    double kappa0 = 0.0;
    double planck_fk1 = 0.0;
    double planck_fk2 = 0.0;
    double planck_bc1 = 0.0;
    double planck_bc2 = 0.0;

  public:
    explicit GoesBand(const std::filesystem::path &file) noexcept
    {
        this->file_path = file;

        this->nc = std::make_unique<netCDF::NcFile>(file, netCDF::NcFile::read);

        this->rad = io::open("NETCDF:\"" + this->file_path.string() + "\":Rad");

        this->width = this->rad->GetRasterXSize();
        this->height = this->rad->GetRasterYSize();

        netCDF::NcVar att = this->nc->getVar("kappa0");
        if (!att.isNull())
        {
            att.getVar(&this->kappa0);
        }
        else
        {
            att = this->nc->getVar("planck_fk1");
            if (!att.isNull())
                att.getVar(&this->planck_fk1);

            att = this->nc->getVar("planck_fk2");
            if (!att.isNull())
                att.getVar(&this->planck_fk2);

            att = this->nc->getVar("planck_bc1");
            if (!att.isNull())
                att.getVar(&this->planck_bc1);

            att = this->nc->getVar("planck_bc2");
            if (!att.isNull())
                att.getVar(&this->planck_bc2);
        }
    }

    [[nodiscard]] std::string getFilename() const noexcept
    {
        const std::string fname(this->file_path.filename().string());
        return fname.substr(0, fname.size() - this->file_path.extension().string().size()); // .nc
    }

    [[nodiscard]] std::string getOutputFilename() const noexcept
    {
        return this->getFilename() + "_EPSG4326.tiff";
    }

    [[nodiscard]] double getKappa0() const noexcept
    {
        return this->kappa0;
    }
    [[nodiscard]] double getPlanck_fk1() const noexcept
    {
        return this->planck_fk1;
    }
    [[nodiscard]] double getPlanck_fk2() const noexcept
    {
        return this->planck_fk2;
    }
    [[nodiscard]] double getPlanck_bc1() const
    {
        return this->planck_bc1;
    }
    [[nodiscard]] double getPlanck_bc2() const
    {
        return this->planck_bc2;
    }

    void read() noexcept
    {
        GDALRasterBand *band = {this->rad->GetRasterBand(1)};
        const double scale_factor = {band->GetScale()};
        const double add_offset = {band->GetOffset()};
        this->noData = {band->GetNoDataValue()};
        this->data = {std::vector<double>(static_cast<size_t>(this->width) * static_cast<size_t>(this->height))};

        io::read(*this->rad, this->data.data(), 1, this->height, this->width, GDT_Float64);

        for (double &pixel : this->data)
        {
            if (std::fabs(pixel - this->noData) <= std::numeric_limits<double>::epsilon()) // Coisas do C++ ...
            {
                if (this->kappa0 > 0.0)
                {
                    pixel = {this->kappa0 * (pixel * scale_factor + add_offset)};
                    continue;
                }

                if (this->planck_fk1 > 0.0)
                {
                    pixel = {(this->planck_fk2 / std::log(this->planck_fk1 / (pixel * scale_factor + add_offset) + 1) -
                              this->planck_bc1) /
                             this->planck_bc2};
                }
            }
            pixel = {std::numeric_limits<double>::quiet_NaN()};
        }
    }

    void to_planar(const double left = -95., const double bottom = -60., const double right = -30.,
                   const double top = 15.) const noexcept
    {
        double geotransform[6];

        this->rad->GetGeoTransform(geotransform);

        // GeoTransform → (origem_x, pixel_x, rotação_x, origem_y, rotação_y, pixel_y)

        const double dst_pixel_res_deg = std::abs(geotransform[1] / ONE_DEGREE_AS_METERS);

        const int dst_width = static_cast<int>((right - left) / dst_pixel_res_deg);

        const int dst_height = static_cast<int>((top - bottom) / dst_pixel_res_deg);

        double dst_geotransform[6] = {
            left, (right - left) / dst_width, 0.0, top, 0.0, -(top - bottom) / dst_height,
        };

        OGRSpatialReference dst_crs;

        dst_crs.importFromEPSG(4326);

        GDALDriver *driver = GetGDALDriverManager()->GetDriverByName("GTiff");

        std::unique_ptr<GDALDataset> dst(
            driver->Create(this->getOutputFilename().c_str(), dst_width, dst_height, 1, GDT_Float64, nullptr));

        dst->SetGeoTransform(dst_geotransform);
        dst->SetSpatialRef(&dst_crs);
        dst->GetRasterBand(1)->SetNoDataValue(std::numeric_limits<double>::quiet_NaN());

        // https://gdal.org/en/stable/api/gdalwarp_cpp.html#_CPPv415GDALWarpOptions
        GDALWarpOptions *opts = GDALCreateWarpOptions();
        opts->papszWarpOptions = CSLSetNameValue(opts->papszWarpOptions, "NUM_THREADS", "ALL_CPUS");

        GDALReprojectImage(GDALDataset::ToHandle(this->rad.get()), nullptr, GDALDataset::ToHandle(dst.get()), nullptr,
                           GRA_Cubic, 0.0, 0.0, nullptr, nullptr, opts);
    }
};

int main(int argc, char *argv[])
{

    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <dataset path>" << std::endl;
        return 1;
    }

    GDALAllRegister();

    std::string ds_path(argv[1]);

    if (!std::filesystem::exists(ds_path))
    {
        std::cerr << "Você passou o caminho para o arquivo corretamente?" << std::endl;
        return 1;
    }

    auto g = GoesBand(ds_path);

    std::cout << "Processando o arquivo: " << g.getFilename() << std::endl
              << "Arquivo de saída: " << g.getOutputFilename() << std::endl
              << "Kappa0: " << g.getKappa0() << std::endl
              << "Planck FK1: " << g.getPlanck_fk1() << std::endl
              << "Planck FK2: " << g.getPlanck_fk2() << std::endl
              << "Planck BC1: " << g.getPlanck_bc1() << std::endl
              << "Planck BC2: " << g.getPlanck_bc2() << std::endl
              << std::endl;

    g.read();

    g.to_planar();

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
