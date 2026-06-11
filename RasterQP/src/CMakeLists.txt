qt_add_executable(rasterqp
    main.cpp
    rasterqp.ui
    rasterqp.cpp
    ImageProcessing.cpp
)

# Use the Widgets module from Qt 6.
target_link_libraries(rasterqp PRIVATE Qt6::Widgets)

# Install the executable
install(TARGETS rasterqp DESTINATION bin)
