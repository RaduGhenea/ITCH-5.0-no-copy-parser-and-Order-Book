cmake_minimum_required(VERSION 3.14)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(Orderbook)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_library(orderbook STATIC
  src/LimitOrderBook.cpp
  src/MatchingEngine.cpp
  src/PriceTimeStrategy.cpp
  src/Ledger.cpp
  src/TrueValue.cpp
  src/Simulation.cpp
)
target_include_directories(orderbook PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)
add_executable(market_sim src/main.cpp)

target_link_libraries(market_sim PRIVATE
  orderbook
)

#testing
include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()





