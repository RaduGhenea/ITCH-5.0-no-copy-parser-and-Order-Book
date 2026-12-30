include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)

FetchContent_MakeAvailable(googletest)

add_executable(orderbook_tests
  core/limit_orderbook_tests.cpp
  core/matching_engine_tests.cpp
  core/randomised_tests.cpp
  core/ledger_tests.cpp
)

target_link_libraries(orderbook_tests
    PRIVATE
        orderbook
        GTest::gtest_main
)

include(GoogleTest)

gtest_discover_tests(orderbook_tests)