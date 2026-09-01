add_executable(${PROJECT_NAME}_exec
    main.cpp
    components/Component.cpp
    components/FaultInjectingComponent.cpp
    components/fdir/Fdir.cpp
    components/turbopump/TurbopumpSensor.cpp
    components/pressure/ChamberPressureSensor.cpp
    components/controller/EngineController.cpp
)

target_link_libraries(${PROJECT_NAME}_exec PRIVATE depsLib)

target_include_directories(${PROJECT_NAME}_exec PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_sources(${PROJECT_NAME}_exec PRIVATE
    components/Component.h
    components/FaultInjectingComponent.h
    components/fdir/Fdir.h
    components/turbopump/TurbopumpSensor.h
    components/pressure/ChamberPressureSensor.h
    components/controller/EngineController.h
)
