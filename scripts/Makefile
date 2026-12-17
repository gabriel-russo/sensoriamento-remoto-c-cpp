CXX = clang++
CXXFLAGS = -Weverything -Wextra -std=c++17 -Wno-c++98-compat -Wno-unsafe-buffer-usage
LINKS = -lgdal -lopencv_core -lopencv_imgproc

raster:
	$(CXX) $(CXXFLAGS) raster.cpp -o raster $(LINKS)

rgb:
	$(CXX) $(CXXFLAGS) rgb.cpp utils.cpp -o rgb $(LINKS)

to_byte:
	$(CXX) $(CXXFLAGS) to_byte.cpp -o to_byte $(LINKS)

numero_digital:
	$(CXX) $(CXXFLAGS) numero_digital.cpp -o numero_digital $(LINKS)

ndvi:
	$(CXX) $(CXXFLAGS) ndvi.cpp utils.cpp -o ndvi $(LINKS)

nuvem:
	$(CXX) $(CXXFLAGS) deteccao_nuvem.cpp utils.cpp -o nuvem $(LINKS)

clean:
	rm -f ./rgb
	rm -f ./ndvi
	rm -f ./raster
	rm -f ./to_byte
	rm -f ./numero_digital
	rm -f ./nuvem

.PHONY = format
format:
	clang-format --style=Microsoft -i *.cpp *.hpp
