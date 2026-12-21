#include "pdi.hpp"
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

void pdi::enhance(std::vector<uint16_t> &img) noexcept
{
    cv::Mat src = cv::Mat(1, static_cast<int>(img.size()), CV_16UC1, img.data());

    cv::Mat dst;

    auto clahe = cv::createCLAHE(40, cv::Size(7, 1));

    clahe->apply(src, dst);

    dst.copyTo(src);
}
