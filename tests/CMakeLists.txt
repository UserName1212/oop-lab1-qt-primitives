function(add_oop_test target_name source_file)
    add_executable(${target_name} ${source_file})
    target_link_libraries(${target_name} PRIVATE
        oop_lab_core
        Qt6::Test
    )
    add_test(NAME ${target_name} COMMAND ${target_name} -platform offscreen)
endfunction()

add_oop_test(TestDatabaseManager TestDatabaseManager.cpp)
add_oop_test(TestPrimitiveFilter TestPrimitiveFilter.cpp)
add_oop_test(TestGraphicsScene TestGraphicsScene.cpp)
add_oop_test(TestShapeCountDelegate TestShapeCountDelegate.cpp)
add_oop_test(TestMainWindowIntegration TestMainWindowIntegration.cpp)
