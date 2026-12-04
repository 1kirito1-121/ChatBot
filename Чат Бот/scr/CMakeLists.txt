add_library(chat_bot_scenarios
	ScenarioManager.cpp
)

target_include_directories(chat_bot_scenarios PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../include")
target_link_libraries(chat_bot_scenarios PUBLIC Qt${QT_VERSION_MAJOR}::Core)

add_executable(chat_bot
	main.cpp
	BotRunner.cpp
	FileManager.cpp
	HttpClient.cpp
	BotCredentials.cpp
	certs.qrc	
	../include/BotRunner.h
	../include/HttpClient.h
)

target_link_libraries(chat_bot PRIVATE
	chat_bot_graphics
	chat_bot_scenarios
	Qt${QT_VERSION_MAJOR}::Widgets
	Qt${QT_VERSION_MAJOR}::Network
)

if(WIN32)
	set_target_properties(chat_bot PROPERTIES WIN32_EXECUTABLE ON)
endif()

install(TARGETS chat_bot RUNTIME DESTINATION . BUNDLE DESTINATION .)
