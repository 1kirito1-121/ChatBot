add_library(chat_bot_graphics
	Ui.cpp
	UiScenario.cpp
)

target_include_directories(chat_bot_graphics PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(chat_bot_graphics PUBLIC Qt${QT_VERSION_MAJOR}::Widgets)
