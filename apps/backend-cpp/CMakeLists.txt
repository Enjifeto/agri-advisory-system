cmake_minimum_required(VERSION 3.16)
project(agri_advisory_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(diagnosis_engine
    src/diagnostic_rule.cpp
    src/diagnosis_engine.cpp
    src/rule_matcher.cpp
)
target_include_directories(diagnosis_engine PUBLIC include)

enable_testing()
add_executable(diagnosis_tests tests/test_diagnosis.cpp)
target_link_libraries(diagnosis_tests PRIVATE diagnosis_engine)
add_test(NAME diagnosis_tests COMMAND diagnosis_tests)

add_library(dsa_learning learning/src/dsa_examples.cpp)
target_include_directories(dsa_learning PUBLIC learning/include)
add_executable(dsa_learning_tests learning/tests/test_dsa_examples.cpp)
target_link_libraries(dsa_learning_tests PRIVATE dsa_learning)
add_test(NAME dsa_learning_tests COMMAND dsa_learning_tests)

add_executable(dsa_learning_demo learning/src/main.cpp)
target_link_libraries(dsa_learning_demo PRIVATE dsa_learning)

add_executable(agri_demo src/main.cpp)
target_link_libraries(agri_demo PRIVATE diagnosis_engine)
