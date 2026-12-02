# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "Чат Бот/gfx/CMakeFiles/chat_bot_graphics_autogen.dir/AutogenUsed.txt"
  "Чат Бот/gfx/CMakeFiles/chat_bot_graphics_autogen.dir/ParseCache.txt"
  "Чат Бот/gfx/chat_bot_graphics_autogen"
  "Чат Бот/scr/CMakeFiles/chat_bot_autogen.dir/AutogenUsed.txt"
  "Чат Бот/scr/CMakeFiles/chat_bot_autogen.dir/ParseCache.txt"
  "Чат Бот/scr/CMakeFiles/chat_bot_scenarios_autogen.dir/AutogenUsed.txt"
  "Чат Бот/scr/CMakeFiles/chat_bot_scenarios_autogen.dir/ParseCache.txt"
  "Чат Бот/scr/chat_bot_autogen"
  "Чат Бот/scr/chat_bot_scenarios_autogen"
  "Чат Бот/test/CMakeFiles/chat_bot_tests_autogen.dir/AutogenUsed.txt"
  "Чат Бот/test/CMakeFiles/chat_bot_tests_autogen.dir/ParseCache.txt"
  "Чат Бот/test/CMakeFiles/scenario_manager_tests_autogen.dir/AutogenUsed.txt"
  "Чат Бот/test/CMakeFiles/scenario_manager_tests_autogen.dir/ParseCache.txt"
  "Чат Бот/test/CMakeFiles/utility_tests_autogen.dir/AutogenUsed.txt"
  "Чат Бот/test/CMakeFiles/utility_tests_autogen.dir/ParseCache.txt"
  "Чат Бот/test/chat_bot_tests_autogen"
  "Чат Бот/test/scenario_manager_tests_autogen"
  "Чат Бот/test/utility_tests_autogen"
  )
endif()
