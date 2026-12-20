add_executable(LightningCanvas
    main.cpp
    resources.qrc
)

# 橡皮指针图标以 Qt 资源嵌入可执行文件（静态库里的资源可能不被链接器拉入）。
set_target_properties(LightningCanvas PROPERTIES AUTORCC ON)

if(WIN32)
    # Windows 下作为 GUI 程序运行，不弹出黑色控制台窗口。
    set_target_properties(LightningCanvas PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(LightningCanvas PRIVATE lc::qt)
