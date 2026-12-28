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
    std::string dataset_name;
    std::uint16_t no_data;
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

        this->no_data = static_cast<std::uint16_t>(this->rad->GetRasterBand(1)->GetNoDataValue());
        this->width = this->rad->GetRasterXSize();
        this->height = this->rad->GetRasterYSize();

        netCDF::NcVar var = this->nc->getVar("kappa0");
        if (!var.isNull())
        {
            var.getVar(&this->kappa0);
        }
        else
        {
            var = this->nc->getVar("planck_fk1");
            if (!var.isNull())
                var.getVar(&this->planck_fk1);

            var = this->nc->getVar("planck_fk2");
            if (!var.isNull())
                var.getVar(&this->planck_fk2);

            var = this->nc->getVar("planck_bc1");
            if (!var.isNull())
                var.getVar(&this->planck_bc1);

            var = this->nc->getVar("planck_bc2");
            if (!var.isNull())
                var.getVar(&this->planck_bc2);
        }

        netCDF::NcGroupAtt att = this->nc->getAtt("dataset_name");
        if (!att.isNull())
        {
            att.getValues(this->dataset_name);
        }
    }

  private:
    size_t getDatePart() const noexcept
    {
        if (this->dataset_name.empty())
        {
            return 0;
        }

        size_t date_part{this->dataset_name.find("_s")};

        if (date_part == std::string_view::npos)
        {
            return 0;
        }

        date_part += 2;

        return date_part;
    }

  public:
    [[nodiscard]] std::string getFilename() const noexcept
    {
        const auto fname{this->file_path.filename().string()};
        const auto extname{this->file_path.extension().string()};

        return fname.substr(0, fname.length() - extname.length());
    }

    [[nodiscard]] std::string getDatasetName() const noexcept
    {
        return this->dataset_name;
    }

    [[nodiscard]] std::string getDay() const noexcept
    {
        const size_t date_part{this->getDatePart()};

        if (!date_part)
        {
            return "";
        }

        return this->dataset_name.substr(date_part + 4, 3);
    }

    [[nodiscard]] std::string getYear() const noexcept
    {
        const size_t date_part{this->getDatePart()};

        if (!date_part)
        {
            return "";
        }

        return this->dataset_name.substr(date_part, 4);
    }

    [[nodiscard]] std::string getHours() const noexcept
    {
        const size_t date_part{this->getDatePart()};

        if (!date_part)
        {
            return "";
        }

        return this->dataset_name.substr(date_part + 7, 2);
    }

    [[nodiscard]] std::string getMinutes() const noexcept
    {
        const size_t date_part{this->getDatePart()};

        if (!date_part)
        {
            return "";
        }

        return this->dataset_name.substr(date_part + 9, 2);
    }

    [[nodiscard]] std::string getSeconds() const noexcept
    {
        const size_t date_part{this->getDatePart()};

        if (!date_part)
        {
            return "";
        }

        return this->dataset_name.substr(date_part + 11, 2);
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
    [[nodiscard]] double getPlanck_bc1() const noexcept
    {
        return this->planck_bc1;
    }
    [[nodiscard]] double getPlanck_bc2() const noexcept
    {
        return this->planck_bc2;
    }

    void process(const double left = -95., const double bottom = -60., const double right = -30.,
                 const double top = 15.) noexcept
    {
        /*
         * Reprojetar GOES para 4326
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

        const auto tmp_file{std::filesystem::temp_directory_path() /
                            std::filesystem::path(this->getFilename() + ".tiff")};

        const std::unique_ptr<GDALDataset> dst(
            driver->Create(tmp_file.c_str(), dst_width, dst_height, 1, GDT_UInt16, nullptr));

        dst->SetGeoTransform(dst_geotransform);
        dst->SetSpatialRef(&dst_crs);
        dst->GetRasterBand(1)->SetNoDataValue(this->no_data);

        // https://gdal.org/en/stable/api/gdalwarp_cpp.html#_CPPv415GDALWarpOptions
        GDALWarpOptions *opts{GDALCreateWarpOptions()};
        opts->papszWarpOptions = CSLSetNameValue(opts->papszWarpOptions, "NUM_THREADS", "ALL_CPUS");

        GDALReprojectImage(GDALDataset::ToHandle(this->rad.get()), nullptr, GDALDataset::ToHandle(dst.get()), nullptr,
                           GRA_Cubic, 0.0, 0.0, nullptr, nullptr, opts);

        /*
         * Converter píxeis de radiância "bruta" em reflectância "pós-processada".
         */

        auto dst_reflec{io::copy_and_add_more_bands(*dst, this->getFilename() + "_reflectance.tiff", 1, GDT_Float64)};

        auto *src_band{this->rad->GetRasterBand(1)};
        auto *dst_band{dst_reflec->GetRasterBand(1)};

        const auto SCALE_FACTOR{src_band->GetScale()};
        const auto ADD_OFFSET{src_band->GetOffset()};
        const auto SRC_NO_DATA{static_cast<std::uint16_t>(src_band->GetNoDataValue())};

        constexpr auto DST_NO_DATA{std::numeric_limits<double>::quiet_NaN()};
        dst_band->SetNoDataValue(DST_NO_DATA);
        const auto DST_WIDTH{dst_reflec->GetRasterXSize()};
        const auto DST_HEIGHT{dst_reflec->GetRasterYSize()};

        const auto DST_IMG_SIZE{static_cast<size_t>(DST_WIDTH) * static_cast<size_t>(DST_HEIGHT)};

        auto rad_data{std::vector<std::uint16_t>(DST_IMG_SIZE)};
        auto data{std::vector<double>(DST_IMG_SIZE)};

        io::read(*dst, rad_data.data(), 1, DST_HEIGHT, DST_WIDTH, GDT_UInt16);

        for (size_t i = 0; i < rad_data.size(); i++)
        {
            const auto pixel{rad_data[i]};

            if (pixel != SRC_NO_DATA)
            {
                if (this->kappa0 > 0.0)
                {
                    data[i] = this->kappa0 * (pixel * SCALE_FACTOR + ADD_OFFSET);
                    continue;
                }

                if (this->planck_fk1 > 0.0)
                {
                    data[i] = (this->planck_fk2 / std::log(this->planck_fk1 / (pixel * SCALE_FACTOR + ADD_OFFSET) + 1) -
                               this->planck_bc1) /
                              this->planck_bc2;
                }
            }
            data[i] = DST_NO_DATA;
        }

        /*
         * Escrever dados processados em disco.
         */

        /* Melhor utilizar os utilitários do GDAL do que criar char ** na mão */
        char **metadata{nullptr};
        metadata = CSLAddNameValue(metadata, "DATASET_NAME", this->getDatasetName().c_str());
        metadata = CSLAddNameValue(metadata, "YEAR", this->getYear().c_str());
        metadata = CSLAddNameValue(metadata, "DAY", this->getDay().c_str());
        metadata = CSLAddNameValue(metadata, "HOURS", this->getHours().c_str());
        metadata = CSLAddNameValue(metadata, "MINUTES", this->getMinutes().c_str());
        metadata = CSLAddNameValue(metadata, "SECONDS", this->getSeconds().c_str());
        dst_reflec->SetMetadata(metadata);

        auto err = dst_band->RasterIO(GF_Write, 0, 0, DST_WIDTH, DST_HEIGHT, data.data(), DST_WIDTH, DST_HEIGHT,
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
              << "Ano: " << g.getYear() << std::endl
              << "Dia: " << g.getDay() << std::endl
              << "Horas: " << g.getHours() << std::endl
              << "Minutos: " << g.getMinutes() << std::endl
              << "Segundos: " << g.getSeconds() << std::endl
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
