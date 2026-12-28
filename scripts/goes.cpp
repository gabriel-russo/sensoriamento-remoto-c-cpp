// Copyright (C) 2026 Gabriel Russo
// See end of file for extended copyright information.

#include "io.hpp"
#include <filesystem>
#include <gdal/gdal_priv.h>
#include <gdal/gdalwarper.h>
#include <netcdf>

class GoesBand
{
    constexpr static double ONE_DEGREE_AS_METERS = 111194.9266445587375;

    std::filesystem::path file_path;
    std::unique_ptr<netCDF::NcFile> nc;
    std::unique_ptr<GDALDataset> rad;
    std::vector<double> data;
    std::uint16_t noData;
    int width = 0;
    int height = 0;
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

        this->noData = static_cast<std::uint16_t>(this->rad->GetRasterBand(1)->GetNoDataValue());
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
        const auto fname = this->file_path.filename().string();
        const auto extname = this->file_path.extension().string();

        return fname.substr(0, fname.length() - extname.length());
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

    void process(const double left = -95., const double bottom = -60., const double right = -30.,
                 const double top = 15.) noexcept
    {
        /*
         * Reproject GOES to 4326
         */

        double geotransform[6];

        this->rad->GetGeoTransform(geotransform);

        // GeoTransform → (origem_x, pixel_x, rotação_x, origem_y, rotação_y, pixel_y)

        const double dst_pixel_res_deg{std::abs(geotransform[1] / ONE_DEGREE_AS_METERS)};

        const int dst_width{static_cast<int>((right - left) / dst_pixel_res_deg)};

        const int dst_height{static_cast<int>((top - bottom) / dst_pixel_res_deg)};

        double dst_geotransform[6] = {
            left, (right - left) / dst_width, 0.0, top, 0.0, -(top - bottom) / dst_height,
        };

        OGRSpatialReference dst_crs;

        dst_crs.importFromEPSG(4326);

        GDALDriver *driver{GetGDALDriverManager()->GetDriverByName("GTiff")};

        const auto tmp_file =
            std::filesystem::temp_directory_path() / std::filesystem::path(this->getFilename() + ".tiff");

        const std::unique_ptr<GDALDataset> dst(
            driver->Create(tmp_file.c_str(), dst_width, dst_height, 1, GDT_UInt16, nullptr));

        dst->SetGeoTransform(dst_geotransform);
        dst->SetSpatialRef(&dst_crs);
        dst->GetRasterBand(1)->SetNoDataValue(this->noData);

        // https://gdal.org/en/stable/api/gdalwarp_cpp.html#_CPPv415GDALWarpOptions
        GDALWarpOptions *opts{GDALCreateWarpOptions()};
        opts->papszWarpOptions = CSLSetNameValue(opts->papszWarpOptions, "NUM_THREADS", "ALL_CPUS");

        GDALReprojectImage(GDALDataset::ToHandle(this->rad.get()), nullptr, GDALDataset::ToHandle(dst.get()), nullptr,
                           GRA_Cubic, 0.0, 0.0, nullptr, nullptr, opts);

        /*
         * Convert raw pixels to reflectance
         */

        auto dst_reflec = io::copy_and_add_more_bands(*dst, this->getFilename() + "_reflectance.tiff", 1, GDT_Float64);

        auto *src_band{this->rad->GetRasterBand(1)};
        auto *dst_band{dst_reflec->GetRasterBand(1)};

        const auto SCALE_FACTOR{src_band->GetScale()};
        const auto ADD_OFFSET{src_band->GetOffset()};
        const auto SRC_NO_DATA{static_cast<std::uint16_t>(src_band->GetNoDataValue())};

        constexpr auto DST_NO_DATA{std::numeric_limits<double>::quiet_NaN()};
        dst_band->SetNoDataValue(DST_NO_DATA);
        const auto DST_WIDTH = dst_reflec->GetRasterXSize();
        const auto DST_HEIGHT = dst_reflec->GetRasterYSize();

        const auto DST_IMG_SIZE = static_cast<size_t>(DST_WIDTH) * static_cast<size_t>(DST_HEIGHT);

        auto rad_data = std::vector<std::uint16_t>(DST_IMG_SIZE);
        this->data.resize(DST_IMG_SIZE);

        io::read(*dst, rad_data.data(), 1, DST_HEIGHT, DST_WIDTH, GDT_UInt16);

        for (size_t i = 0; i < rad_data.size(); i++)
        {
            const auto pixel = rad_data[i];

            if (pixel != SRC_NO_DATA)
            {
                if (this->kappa0 > 0.0)
                {
                    this->data[i] = this->kappa0 * (pixel * SCALE_FACTOR + ADD_OFFSET);
                    continue;
                }

                if (this->planck_fk1 > 0.0)
                {
                    this->data[i] =
                        (this->planck_fk2 / std::log(this->planck_fk1 / (pixel * SCALE_FACTOR + ADD_OFFSET) + 1) -
                         this->planck_bc1) /
                        this->planck_bc2;
                }
            }
            this->data[i] = DST_NO_DATA;
        }

        auto err = dst_band->RasterIO(GF_Write, 0, 0, DST_WIDTH, DST_HEIGHT, this->data.data(), DST_WIDTH, DST_HEIGHT,
                                      GDT_Float64, 0, 0, nullptr);

        if (err)
        {
            std::cerr << "Erro ao escrever arquivo de reflectância." << std::endl;
        }

        std::filesystem::remove(tmp_file);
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
              << "Kappa0: " << g.getKappa0() << std::endl
              << "Planck FK1: " << g.getPlanck_fk1() << std::endl
              << "Planck FK2: " << g.getPlanck_fk2() << std::endl
              << "Planck BC1: " << g.getPlanck_bc1() << std::endl
              << "Planck BC2: " << g.getPlanck_bc2() << std::endl
              << std::endl;

    g.process();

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
