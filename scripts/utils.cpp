#include "utils.hpp"
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

std::unique_ptr<GDALDataset> sr::open(const std::filesystem::path &raster_path) noexcept
{
    GDALDataset *ds = GDALDataset::FromHandle(GDALOpen(raster_path.c_str(), GA_ReadOnly));

    if (!ds)
    {
        return std::unique_ptr<GDALDataset>(nullptr);
    }

    return std::unique_ptr<GDALDataset>(ds);
}

std::unique_ptr<GDALDataset> sr::copy_and_add_more_bands(GDALDataset &src, const std::filesystem::path &dst, int count,
                                                         GDALDataType dtype) noexcept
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

bool sr::copy_data(GDALDataset &src, GDALDataset &dst, int src_band_n, int dst_band_n, GDALDataType dtype) noexcept
{
    auto *in_band = src.GetRasterBand(src_band_n);

    auto *out_band = dst.GetRasterBand(dst_band_n);

    const int width = src.GetRasterXSize();

    std::vector<GInt16> data(static_cast<size_t>(src.GetRasterXSize()), 0);

    for (int i = 0; i < src.GetRasterYSize(); i++)
    {
        auto err_in = in_band->RasterIO(GF_Read, 0, i, width, 1, data.data(), width, 1, dtype, 0, 0, nullptr);

        if (err_in)
            return false;

        auto err_out = out_band->RasterIO(GF_Write, 0, i, width, 1, data.data(), width, 1, dtype, 0, 0, nullptr);

        if (err_out)
            return false;
    }

    return true;
}

void sr::enhance(std::vector<uint16_t> &img) noexcept
{
    cv::Mat src = cv::Mat(1, static_cast<int>(img.size()), CV_16UC1, img.data());

    cv::Mat dst;

    auto clahe = cv::createCLAHE(40, cv::Size(7, 1));

    clahe->apply(src, dst);

    dst.copyTo(src);
}

void sr::show_info(GDALDataset &ds) noexcept
{
    printf("---> Informações do Driver:\n Nome curto: %s | Nome longo: %s\n", ds.GetDriver()->GetDescription(),
           ds.GetDriver()->GetMetadataItem(GDAL_DMD_LONGNAME));

    printf("---> Estrutura:\n Linhas: %d | Colunas: %d | Bandas: %d\n | Dtype: %d\n", ds.GetRasterXSize(),
           ds.GetRasterYSize(), ds.GetRasterCount(), ds.GetRasterBand(1)->GetRasterDataType());

    const char *proj = ds.GetProjectionRef();

    if (!proj)
    {
        printf("---> SRC: Sem projeção definida\n");
        return;
    }

    printf("---> SRC: %s\n", proj);
}

bool sr::read(GDALDataset &src, void *vec, int band_number, int rows_qty, int columns_qty, GDALDataType dtype) noexcept
{
    auto err = src.GetRasterBand(band_number)
                   ->RasterIO(GF_Read, 0, 0, columns_qty, rows_qty, vec, columns_qty, rows_qty, dtype, 0, 0, nullptr);

    if (err)
    {
        return false;
    }

    return true;
}

bool sr::read_line(GDALDataset &src, void *vec, int band_number, int row_size, int row_number,
                   GDALDataType dtype) noexcept
{
    auto err = src.GetRasterBand(band_number)
                   ->RasterIO(GF_Read, 0, row_number, row_size, 1, vec, row_size, 1, dtype, 0, 0, nullptr);

    if (err)
    {
        return false;
    }

    return true;
}
