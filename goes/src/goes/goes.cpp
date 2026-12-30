#include "goes/goes.hpp"
#include "utils/io.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <gdal/gdalwarper.h>
#include <random>

Goes::Band::Band(const std::filesystem::path &file) noexcept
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

size_t Goes::Band::getDatePart() const noexcept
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

std::filesystem::path Goes::Band::temporary_processing_tiff() const noexcept
{
    std::string tmp_filename = this->getFilename(); /* O nome já é complexo por si só, quase uma criptografia */
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(tmp_filename.begin(), tmp_filename.end(), g);

    return std::filesystem::temp_directory_path() / std::filesystem::path(tmp_filename + ".tiff");
}

[[nodiscard]] std::string Goes::Band::getFilename() const noexcept
{
    const auto fname{this->file_path.filename().string()};
    const auto extname{this->file_path.extension().string()};

    return fname.substr(0, fname.length() - extname.length());
}

[[nodiscard]] std::string Goes::Band::getDatasetName() const noexcept
{
    return this->dataset_name;
}

[[nodiscard]] std::string Goes::Band::getDay() const noexcept
{
    const size_t date_part{this->getDatePart()};

    if (!date_part)
    {
        return "";
    }

    return this->dataset_name.substr(date_part + 4, 3);
}

[[nodiscard]] std::string Goes::Band::getYear() const noexcept
{
    const size_t date_part{this->getDatePart()};

    if (!date_part)
    {
        return "";
    }

    return this->dataset_name.substr(date_part, 4);
}

[[nodiscard]] std::string Goes::Band::getHours() const noexcept
{
    const size_t date_part{this->getDatePart()};

    if (!date_part)
    {
        return "";
    }

    return this->dataset_name.substr(date_part + 7, 2);
}

[[nodiscard]] std::string Goes::Band::getMinutes() const noexcept
{
    const size_t date_part{this->getDatePart()};

    if (!date_part)
    {
        return "";
    }

    return this->dataset_name.substr(date_part + 9, 2);
}

[[nodiscard]] std::string Goes::Band::getSeconds() const noexcept
{
    const size_t date_part{this->getDatePart()};

    if (!date_part)
    {
        return "";
    }

    return this->dataset_name.substr(date_part + 11, 2);
}

[[nodiscard]] Time Goes::Band::getTime() const noexcept
{
    const int year{std::stoi(this->getYear())};
    int day{std::stoi(this->getDay())};
    const int hour{std::stoi(this->getHours())};
    const int min{std::stoi(this->getMinutes())};
    const double sec{std::stod(this->getSeconds())};

    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;

    const std::array<int, 12> daysInMonth{31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    int month = 0;
    while (month < 12 && day > daysInMonth[static_cast<size_t>(month)])
    {
        day -= daysInMonth[static_cast<size_t>(month++)];
    }

    month += 1;

    return {year, month, day, hour, min, sec};
}

[[nodiscard]] double Goes::Band::getKappa0() const noexcept
{
    return this->kappa0;
}

[[nodiscard]] double Goes::Band::getPlanckFk1() const noexcept
{
    return this->planck_fk1;
}

[[nodiscard]] double Goes::Band::getPlanckFk2() const noexcept
{
    return this->planck_fk2;
}

[[nodiscard]] double Goes::Band::getPlanckBc1() const noexcept
{
    return this->planck_bc1;
}

[[nodiscard]] double Goes::Band::getPlanckBc2() const noexcept
{
    return this->planck_bc2;
}

void Goes::Band::process(const double left, const double bottom, const double right, const double top) const noexcept
{
    /*
     * Reprojetar GOES para 4326
     */

    std::array<double, 6> geotransform{};

    this->rad->GetGeoTransform(geotransform.data());

    // GeoTransform → (origem_x, pixel_x, rotação_x, origem_y, rotação_y, pixel_y)

    const double dst_pixel_res_deg{std::abs(geotransform[1] / ONE_DEGREE_AS_METERS)};

    const int dst_width{static_cast<int>((right - left) / dst_pixel_res_deg)};

    const int dst_height{static_cast<int>((top - bottom) / dst_pixel_res_deg)};

    std::array<double, 6> dst_geotransform = {
        left, (right - left) / dst_width, 0.0, top, 0.0, -(top - bottom) / dst_height,
    };

    OGRSpatialReference dst_crs;

    dst_crs.importFromEPSG(4326);

    GDALDriver *driver{GetGDALDriverManager()->GetDriverByName("GTiff")};

    const auto tmp_file{this->temporary_processing_tiff()};

    const std::unique_ptr<GDALDataset> dst(
        driver->Create(tmp_file.c_str(), dst_width, dst_height, 1, GDT_UInt16, nullptr));

    dst->SetGeoTransform(dst_geotransform.data());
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

    /* Correção do espalhamento do brilho solar */
    constexpr double DEG_TO_RAD = M_PI / 180;
    Location loc{};
    loc.pressure = 101.0;
    loc.temperature = 283.0;
    Time time = this->getTime();

    for (size_t i = 0; i < rad_data.size(); i++)
    {
        const auto pixel{rad_data[i]};

        if (pixel == SRC_NO_DATA)
        {
            data[i] = DST_NO_DATA;
        }

        /* Rad para Reflec */
        if (this->kappa0 > 0.0)
        {
            data[i] = this->kappa0 * (pixel * SCALE_FACTOR + ADD_OFFSET);

            int line = static_cast<int>(i) / DST_WIDTH;
            int column = static_cast<int>(i) % DST_WIDTH;

            double latitude{};
            double longitude{};

            GDALApplyGeoTransform(dst_geotransform.data(), column + 0.5, line + 0.5, &longitude, &latitude);

            loc.latitude = latitude * DEG_TO_RAD; // SolTrack: Se for trabalhar com radianos vai ser tudo radianos...
            loc.longitude = longitude * DEG_TO_RAD;

            Position pos{};

            SolTrack(time, loc, &pos, 0, 0, 0, 0);

            /* 0.55 é um limiar ótimo, abaixo disso o píxel estoura. */
            if (pos.altitude > 0.05)
            {
                data[i] = data[i] / std::sin(std::max(pos.altitude, 0.55));
                continue;
            }

            /* Píxeis bem escuros, um leve brilho */
            if (pos.altitude > 0)
            {
                data[i] = data[i] / 0.67;
                continue;
            }

            /* Píxeis noturnos que não servem pra nada. Podem ser substituídos por píxeis de outras bandas. */
            data[i] = DST_NO_DATA;
            continue;
        }

        /* Temperatura de brilho */
        if (this->planck_fk1 > 0.0)
        {
            data[i] = (this->planck_fk2 / std::log(this->planck_fk1 / (pixel * SCALE_FACTOR + ADD_OFFSET) + 1) -
                       this->planck_bc1) /
                      this->planck_bc2;
        }
    }

    /*
     * Escrever dados processados em disco.
     */

    /* Melhor utilizar os utilitários do GDAL do que criar char ** na mão */
    char **metadata{nullptr};
    metadata = CSLAddNameValue(metadata, "DATASET_NAME", this->getDatasetName().c_str());
    metadata = CSLAddNameValue(metadata, "YEAR", this->getYear().c_str());
    metadata = CSLAddNameValue(metadata, "MONTH", std::to_string(time.month).c_str());
    metadata = CSLAddNameValue(metadata, "DAY", std::to_string(time.day).c_str());
    metadata = CSLAddNameValue(metadata, "JULIAN_DAY", this->getDay().c_str());
    metadata = CSLAddNameValue(metadata, "HOURS", this->getHours().c_str());
    metadata = CSLAddNameValue(metadata, "MINUTES", this->getMinutes().c_str());
    metadata = CSLAddNameValue(metadata, "SECONDS", this->getSeconds().c_str());
    dst_reflec->SetMetadata(metadata);

    if (dst_band->RasterIO(GF_Write, 0, 0, DST_WIDTH, DST_HEIGHT, data.data(), DST_WIDTH, DST_HEIGHT, GDT_Float64, 0, 0,
                           nullptr))
    {
        std::cerr << "Erro ao escrever arquivo de reflectância." << std::endl;
    }

    std::filesystem::remove(tmp_file);
}
