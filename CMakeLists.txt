cmake_minimum_required(VERSION 3.15)
project(power_analyser C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Enable all warnings — good engineering practice
add_compile_options(-Wall -Wextra -Wpedantic)

add_executable(power_analyser
    main.c
    waveform.c
    io.c
)

# Link the math library (-lm) required for sqrt(), fabs()
target_link_libraries(power_analyser m)
