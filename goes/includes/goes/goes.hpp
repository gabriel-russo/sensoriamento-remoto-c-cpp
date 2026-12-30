#ifndef GOES_HPP
#define GOES_HPP

#include <filesystem>
#include <string>
#include <memory>
#include <netcdf>
#include <gdal/gdal_priv.h>

extern "C" {
#include "SolTrack.h"
}

namespace Goes {
    class Band {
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

        size_t getDatePart() const noexcept;

    public:
        explicit Band(const std::filesystem::path &file) noexcept;

        [[nodiscard]] std::string getFilename() const noexcept;

        [[nodiscard]] std::string getDatasetName() const noexcept;

        [[nodiscard]] std::string getDay() const noexcept;

        [[nodiscard]] std::string getYear() const noexcept;

        [[nodiscard]] std::string getHours() const noexcept;

        [[nodiscard]] std::string getMinutes() const noexcept;

        [[nodiscard]] std::string getSeconds() const noexcept;

        [[nodiscard]] Time getTime() const noexcept;

        [[nodiscard]] double getKappa0() const noexcept;

        [[nodiscard]] double getPlanckFk1() const noexcept;

        [[nodiscard]] double getPlanckFk2() const noexcept;

        [[nodiscard]] double getPlanckBc1() const noexcept;

        [[nodiscard]] double getPlanckBc2() const noexcept;

        void process(const double left = -95., const double bottom = -60., const double right = -30.,
                     const double top = 15.) const noexcept;
    };
}

#endif
