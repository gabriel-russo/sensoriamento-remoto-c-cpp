CXX = clang++
CXXFLAGS = -Weverything -Wextra -std=c++17 -Wno-c++98-compat -Wno-unsafe-buffer-usage
LINK_GDAL = -lgdal
LINK_CV2 = -lopencv_core -lopencv_imgproc

raster:
	$(CXX) $(CXXFLAGS) raster.cpp -o raster $(LINK_GDAL)

rgb:
	$(CXX) $(CXXFLAGS) rgb.cpp io.cpp -o rgb $(LINK_GDAL)

to_byte:
	$(CXX) $(CXXFLAGS) to_byte.cpp -o to_byte $(LINK_GDAL)

numero_digital:
	$(CXX) $(CXXFLAGS) numero_digital.cpp -o numero_digital $(LINK_GDAL)

ndvi:
	$(CXX) $(CXXFLAGS) ndvi.cpp io.cpp pdi.cpp -o ndvi $(LINK_GDAL) $(LINK_CV2)

csdsi:
	$(CXX) $(CXXFLAGS) csdsi.cpp io.cpp -o csdsi $(LINK_GDAL)

clean:
	rm -f ./raster
	rm -f ./rgb
	rm -f ./to_byte
	rm -f ./numero_digital
	rm -f ./ndvi
	rm -f ./csdsi

.PHONY = format
format:
	clang-format --style=Microsoft -i *.cpp *.hpp
