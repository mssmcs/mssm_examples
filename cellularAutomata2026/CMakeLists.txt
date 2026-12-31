cmake_minimum_required(VERSION 3.22)



# SUPPORTS_OS_Linux

# SUPPORTS_OS_Darwin

# SUPPORTS_OS_Windows



set(PROJECT_DESCRIPTION "Cellular automata layout demo")

set(PROJECT_VERSION 0.1.0.0)

set(PROJECT_COMPANY_NAME "MSSM")

set(PROJECT_COMPANY_NAMESPACE "com.mssm")



set(LIBRARIES layout mssm_graphics_webgpu image rand json)



include(${CMAKE_SOURCE_DIR}/../libraries/cmake/ProjectInit.cmake)



file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/saves" CA2026_SAVE_ROOT_PATH)



set(CA2026_WORLD_SOURCES
  src/world/CaWorldInit.cpp
)

set(CA2026_RULE_SOURCES
  src/rules/CaSavePaths.cpp
  src/rules/CaRuleRandomBands.cpp
  src/rules/LifeRuleLibrary.cpp
  src/rules/Block44RuleLibrary.cpp
  src/rules/CaRuleLibrary.cpp
)

set(CA2026_SOURCES
  main.cpp
  src/core/neighborhood.cpp
  src/flavors/block44/Block44Simulation.cpp
  src/flavors/life/LifeRuleTable.cpp
  src/flavors/life/LifeRuleRandomizer.cpp
  src/flavors/life/LifeSimulation.cpp
  src/history/RingBufferWorldHistory.cpp
  ${CA2026_WORLD_SOURCES}
  ${CA2026_RULE_SOURCES}
  src/simulation/CaSimulationController.cpp
  src/view/CaGridView.cpp
  src/ui/CaGridPanel.cpp
  src/ui/CaStatusPanel.cpp
  src/ui/CaLibraryPanel.cpp
  src/ui/buildLayout.cpp
)



add_executable(${PROJECT_NAME} ${CA2026_SOURCES})



target_compile_definitions(${PROJECT_NAME} PRIVATE CA2026_SAVE_ROOT="${CA2026_SAVE_ROOT_PATH}")

target_compile_options(${PROJECT_NAME} PRIVATE -fno-diagnostics-color)



target_include_directories(${PROJECT_NAME} PRIVATE

  ${CMAKE_CURRENT_SOURCE_DIR}/src

  ${CMAKE_CURRENT_SOURCE_DIR}/src/core

  ${CMAKE_CURRENT_SOURCE_DIR}/src/simulation

  ${CMAKE_CURRENT_SOURCE_DIR}/src/flavors/block44

  ${CMAKE_CURRENT_SOURCE_DIR}/src/flavors/life

  ${CMAKE_CURRENT_SOURCE_DIR}/src/view

  ${CMAKE_CURRENT_SOURCE_DIR}/src/ui

  ${CMAKE_CURRENT_SOURCE_DIR}/src/rules

  ${CMAKE_CURRENT_SOURCE_DIR}/src/world

  ${CMAKE_CURRENT_SOURCE_DIR}/src/history

)



if(DEFINED PROJECT_OUTPUT_NAME AND NOT PROJECT_OUTPUT_NAME STREQUAL "")

  set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "${PROJECT_OUTPUT_NAME}")

endif()



if(MSSM_BUILD_TESTS)

  include(${CMAKE_SOURCE_DIR}/../libraries/cmake/MssmTest.cmake)

  mssm_add_gtest(cellular_automata2026_tests

    SOURCES

      tests/ca_simulation_tests.cpp

      tests/ca_rule_library_tests.cpp

      tests/ca_rule_random_bands_tests.cpp

      src/core/neighborhood.cpp

      src/flavors/block44/Block44Simulation.cpp

      src/flavors/life/LifeRuleTable.cpp

      src/flavors/life/LifeRuleRandomizer.cpp

      src/flavors/life/LifeSimulation.cpp

      src/history/RingBufferWorldHistory.cpp

      ${CA2026_WORLD_SOURCES}

      ${CA2026_RULE_SOURCES}

      src/simulation/CaSimulationController.cpp

    LINK_LIBS
      mssm_rand
      json
      mssm_color
  )

  target_compile_definitions(cellular_automata2026_tests PRIVATE CA2026_SAVE_ROOT="${CA2026_SAVE_ROOT_PATH}")

  target_include_directories(cellular_automata2026_tests PRIVATE

    ${CMAKE_CURRENT_SOURCE_DIR}/src

    ${CMAKE_CURRENT_SOURCE_DIR}/src/core

    ${CMAKE_CURRENT_SOURCE_DIR}/src/simulation

    ${CMAKE_CURRENT_SOURCE_DIR}/src/flavors/block44

    ${CMAKE_CURRENT_SOURCE_DIR}/src/flavors/life

    ${CMAKE_CURRENT_SOURCE_DIR}/src/rules

    ${CMAKE_CURRENT_SOURCE_DIR}/src/world

    ${CMAKE_CURRENT_SOURCE_DIR}/src/history

  )

endif()



include(${CMAKE_SOURCE_DIR}/../libraries/cmake/ProjectFinalize.cmake)

