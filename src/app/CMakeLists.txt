add_executable(LightningCanvas main.cpp)

if(WIN32)
    # Windows 下作为 GUI 程序运行，不弹出黑色控制台窗口。
    set_target_properties(LightningCanvas PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(LightningCanvas PRIVATE lc::qt)
