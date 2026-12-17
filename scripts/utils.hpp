#ifndef SCRIPTS_UTILS_H
#define SCRIPTS_UTILS_H

#include "gdal/gdal_priv.h"
#include <filesystem>
#include <memory>
#include <vector>

namespace sr
{
std::unique_ptr<GDALDataset> open(const std::filesystem::path &raster_path) noexcept;

std::unique_ptr<GDALDataset> copy_and_add_more_bands(GDALDataset &src, const std::filesystem::path &dst, int count,
                                                     GDALDataType dtype) noexcept;

bool copy_data(GDALDataset &src, GDALDataset &dst, int src_band_n = 1, int dst_band_n = 1,
               GDALDataType dtype = GDT_Int16) noexcept;

void enhance(std::vector<uint16_t> &img) noexcept;

void show_info(GDALDataset &ds) noexcept;

bool read(GDALDataset &src, void *vec, int band_number, int rows_qty, int columns_qty, GDALDataType dtype) noexcept;

bool read_line(GDALDataset &src, void *vec, int band_number, int row_size, int row_number, GDALDataType dtype) noexcept;

} // namespace sr

#endif
