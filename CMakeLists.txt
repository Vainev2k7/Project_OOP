cmake_minimum_required(VERSION 3.16)
project(ParkingLot CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Tầng Domain: KHÔNG liên kết infrastructure, không I/O.
file(GLOB_RECURSE DOMAIN_SRC CONFIGURE_DEPENDS src/domain/*.cpp)
add_library(domain_core STATIC ${DOMAIN_SRC})
target_include_directories(domain_core PUBLIC src)

# Tầng Infrastructure: cài đặt các port của domain.
file(GLOB_RECURSE INFRA_SRC CONFIGURE_DEPENDS src/infrastructure/*.cpp)
add_library(infra_real STATIC ${INFRA_SRC})
target_link_libraries(infra_real PUBLIC domain_core)

# Presentation + main: nơi duy nhất nối các tầng.
file(GLOB_RECURSE UI_SRC CONFIGURE_DEPENDS src/presentation/*.cpp)
add_executable(parking_app src/main.cpp ${UI_SRC})
target_link_libraries(parking_app PRIVATE domain_core infra_real)

# Test: chỉ domain_core + fakes (test cần tệp thật mới link thêm infra_real).
file(GLOB TEST_SRC CONFIGURE_DEPENDS tests/*.cpp)
add_executable(parking_tests ${TEST_SRC})
target_include_directories(parking_tests PRIVATE tests)
target_link_libraries(parking_tests PRIVATE domain_core)
