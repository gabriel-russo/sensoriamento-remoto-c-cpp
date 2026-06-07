#define CL_HPP_TARGET_OPENCL_VERSION 200
#include <CL/opencl.hpp>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>

int main() {
    // 1. Leitura do arquivo do Kernel (.cl)
    std::ifstream kernelFile("kernel.cl");
    if (!kernelFile.is_open()) {
        std::cerr << "Falha ao abrir o arquivo kernel.cl" << std::endl;
        return -1;
    }
    std::stringstream buffer;
    buffer << kernelFile.rdbuf();
    std::string kernelSource = buffer.str();

    // 2. Leitura da imagem
    cv::Mat inputImg = cv::imread("lena_gray_256.tif", cv::IMREAD_GRAYSCALE);
    if (inputImg.empty()) {
        std::cerr << "Falha ao abrir entrada.tif" << std::endl;
        return -1;
    }

    int width = inputImg.cols;
    int height = inputImg.rows;
    size_t imgSize = width * height * sizeof(uchar);
    cv::Mat outputImg(height, width, CV_8UC1);

    // 3. Setup OpenCL
    std::vector<cl::Platform> platforms;
    cl::Platform::get(&platforms);
    if (platforms.empty()) return -1;

    std::vector<cl::Device> devices;
    platforms[0].getDevices(CL_DEVICE_TYPE_ALL, &devices);
    if (devices.empty()) return -1;

    cl::Device device = devices[0];
    cl::Context context({device});
    cl::CommandQueue queue(context, device);

    // 4. Alocação de memória na GPU
    cl::Buffer bufferIn(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, imgSize, inputImg.data);
    cl::Buffer bufferOut(context, CL_MEM_WRITE_ONLY, imgSize);

    // 5. Compilação do Kernel a partir da string lida do arquivo
    cl::Program program(context, kernelSource);
    
    if (program.build({device}) != CL_SUCCESS) {
        std::cerr << "Erro de compilação no Kernel:\n" 
                  << program.getBuildInfo<CL_PROGRAM_BUILD_LOG>(device) << std::endl;
        return -1;
    }

    cl::Kernel kernel(program, "negative_filter");
    kernel.setArg(0, bufferIn);
    kernel.setArg(1, bufferOut);
    kernel.setArg(2, width);
    kernel.setArg(3, height);

    // 6. Execução e Leitura
    queue.enqueueNDRangeKernel(kernel, cl::NullRange, cl::NDRange(width, height), cl::NullRange);
    queue.enqueueReadBuffer(bufferOut, CL_TRUE, 0, imgSize, outputImg.data);

    // 7. Gravação do resultado
    cv::imwrite("saida_negativo.tif", outputImg);
    std::cout << "Sucesso. Arquivo salvo." << std::endl;

    return 0;
}
