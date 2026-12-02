find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)

add_executable(chat_bot_tests ScenarioEditorTests.cpp)
target_link_libraries(chat_bot_tests PRIVATE
	chat_bot_graphics
	Qt${QT_VERSION_MAJOR}::Test
)

add_executable(scenario_manager_tests ScenarioManagerTests.cpp)
target_link_libraries(scenario_manager_tests PRIVATE
	chat_bot_scenarios
	Qt${QT_VERSION_MAJOR}::Test
)

add_executable(utility_tests
	UtilityTests.cpp
	../scr/FileManager.cpp
	../scr/BotCredentials.cpp
)
target_include_directories(utility_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(utility_tests PRIVATE Qt${QT_VERSION_MAJOR}::Test)

add_test(NAME scenario_editor_tests COMMAND chat_bot_tests)
add_test(NAME scenario_manager_tests COMMAND scenario_manager_tests)
add_test(NAME utility_tests COMMAND utility_tests)
set_tests_properties(scenario_editor_tests scenario_manager_tests utility_tests PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
